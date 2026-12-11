#ifdef WORKBENCH
//! What the Catalog of the Loadout Editor lists: the gear that fits the slots of the loaded character.
enum GDC_ELoadoutCatalogView
{
	WORN,		//!< clothing for each worn slot (same LoadoutAreaType)
	WEAPONS,	//!< weapons and throwables for each weapon slot (same WeaponSlotType)
	EQUIPMENT,	//!< items for each equipment slot (binoculars, watch: item type accepted by the slot)
	MAGAZINES,	//!< magazines fitting the weapons of the panel (MagazineWell)
	ITEMS		//!< every other inventory item
}

//! Kind of a catalog prefab
enum GDC_ELoadoutCatalogKind
{
	WORN,		//!< has a BaseLoadoutClothComponent
	WEAPON,		//!< has a WeaponComponent (weapons, grenades)
	MAGAZINE,	//!< has a BaseMagazineComponent with a MagazineWell (magazines, rockets)
	ITEM		//!< any other inventory item
}

//! One prefab of the catalog and what it fits.
class GDC_LoadoutCatalogEntry
{
	ResourceName m_Prefab;
	GDC_ELoadoutCatalogKind m_eKind;

	//! WORN: LoadoutAreaType class; WEAPON: WeaponSlotType; MAGAZINE: MagazineWell class; ITEM: empty
	string m_sKey;

	//! ECommonItemType name, empty when unknown
	string m_sItemType;

	//! -1 when unknown
	float m_fWeight = -1;

	//! Lower-case path, matched by the filter words
	string m_sSearchText;
}

//! A catalog result: one prefab for one slot of the loaded character.
class GDC_LoadoutCatalogMatch
{
	GDC_ELoadoutCatalogView m_eView;

	//! Slot the prefab goes to: worn slot name, weapon slot key or equipment slot name; empty for the inventory
	string m_sTarget;

	//! "Vest", "Weapon slot 0 (primary)"...
	string m_sSlotLabel;

	ResourceName m_Prefab;

	//! "1.2 kg, worn"...
	string m_sDetails;
}

//! Prefabs of the loaded addons that a character can wear, hold or carry, classified once per Workbench session.
//! Prefabs are found by path (the folders of the Catalog), then read: nothing is spawned.
class GDC_LoadoutCatalog
{
	static const string DEFAULT_FOLDERS = "Prefabs/Characters,Prefabs/Weapons,Prefabs/Items";

	protected static ref GDC_LoadoutCatalog s_Instance;

	ref array<ref GDC_LoadoutCatalogEntry> m_aEntries = {};

	//! Prefabs found in the folders, classified or not
	int m_iScanned;

	protected string m_sFolders;

	//------------------------------------------------------------------------------------------------
	//! \return the catalog of the given folders, built on first use and kept for the Workbench session
	//! \param rescan builds it again, for addons loaded or changed since
	static GDC_LoadoutCatalog Get(string folders, bool rescan, WBProgressDialog progress = null)
	{
		if (s_Instance && !rescan && s_Instance.m_sFolders == folders)
			return s_Instance;

		GDC_LoadoutCatalog catalog = new GDC_LoadoutCatalog();
		catalog.Build(folders, progress);
		s_Instance = catalog;
		return catalog;
	}

	//------------------------------------------------------------------------------------------------
	//! \return the catalog already built, null before the first Get
	static GDC_LoadoutCatalog GetBuilt()
	{
		return s_Instance;
	}

	//------------------------------------------------------------------------------------------------
	//! \return the folders this catalog was built from
	string GetFolders()
	{
		return m_sFolders;
	}

	//------------------------------------------------------------------------------------------------
	//! Searches the .et files of the folders ("Prefabs/Characters,Prefabs/Weapons") in every loaded addon, then
	//! classifies them. A prefab overridden by several addons is read once, in its final version.
	void Build(string folders, WBProgressDialog progress = null)
	{
		m_sFolders = folders;
		m_aEntries.Clear();

		array<string> roots = {};
		folders.Split(",", roots, true);

		array<ResourceName> found = {};
		array<string> fileSystems = SCR_AddonTool.GetAllAddonFileSystems();
		foreach (string fileSystem : fileSystems)
		{
			foreach (string root : roots)
			{
				root.TrimInPlace();
				if (!root.IsEmpty())
					Workbench.SearchResources(found.Insert, { "et" }, null, fileSystem + root);
			}
		}

		set<string> seen = new set<string>();
		array<string> unique = {};
		foreach (ResourceName prefab : found)
		{
			string resourceName = prefab;
			if (!resourceName.StartsWith("{"))
				resourceName = Workbench.GetResourceName(resourceName);

			if (resourceName.IsEmpty() || seen.Contains(resourceName))
				continue;

			seen.Insert(resourceName);
			unique.Insert(resourceName);
		}

		// sorted by path: prefabs of a folder stay together in the results
		unique.Sort();
		m_iScanned = unique.Count();

		GDC_LoadoutItemCache cache = new GDC_LoadoutItemCache();
		foreach (int index, string prefab : unique)
		{
			if (progress && index % 100 == 0)
			{
				progress.SetActionTitle(string.Format("Reading prefab %1 / %2", index, m_iScanned));
				float ratio = index;
				ratio /= Math.Max(m_iScanned, 1);
				progress.SetProgress(ratio);
			}

			GDC_LoadoutCatalogEntry entry = Classify(prefab, cache);
			if (entry)
				m_aEntries.Insert(entry);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! \return what the prefab is for a character, null when it cannot be carried (character, vehicle, prop, base prefab)
	static GDC_LoadoutCatalogEntry Classify(ResourceName prefab, notnull GDC_LoadoutItemCache cache)
	{
		// base prefabs ("Rifle_Base", "Vest_ALICE_base") are not meant to be used, preview prefabs not either
		string fileName = FilePath.StripExtension(FilePath.StripPath(prefab.GetPath()));
		fileName.ToLower();
		if (fileName.EndsWith("_base") || fileName.Contains("preview"))
			return null;

		Resource resource = Resource.Load(prefab);
		if (!resource || !resource.IsValid())
			return null;

		IEntitySource source = SCR_BaseContainerTools.FindEntitySource(resource);
		if (!source)
			return null;

		// a character carries an inventory storage, which is an item component too
		if (SCR_BaseContainerTools.FindComponentSource(source, BaseLoadoutManagerComponent))
			return null;

		if (!SCR_BaseContainerTools.FindComponentSource(source, InventoryItemComponent))
			return null;

		GDC_LoadoutCatalogEntry entry = new GDC_LoadoutCatalogEntry();
		entry.m_Prefab = prefab;
		entry.m_eKind = GDC_ELoadoutCatalogKind.ITEM;
		GDC_LoadoutItemInfo info = cache.Get(prefab);
		entry.m_sItemType = info.m_sType;
		entry.m_fWeight = info.m_fWeight;
		entry.m_sSearchText = prefab.GetPath();
		entry.m_sSearchText.ToLower();

		IEntityComponentSource cloth = SCR_BaseContainerTools.FindComponentSource(source, BaseLoadoutClothComponent);
		if (cloth)
		{
			BaseContainer area = cloth.GetObject("AreaType");
			if (!area)
				return null;

			entry.m_eKind = GDC_ELoadoutCatalogKind.WORN;
			entry.m_sKey = area.GetClassName();
			return entry;
		}

		if (SCR_BaseContainerTools.FindComponentSource(source, BaseMagazineComponent))
		{
			string well = GDC_LoadoutAnalysis.ReadMagazineWell(prefab);
			if (!well.IsEmpty())
			{
				entry.m_eKind = GDC_ELoadoutCatalogKind.MAGAZINE;
				entry.m_sKey = well;
			}

			return entry;
		}

		IEntityComponentSource weapon = SCR_BaseContainerTools.FindComponentSource(source, WeaponComponent);
		if (weapon)
		{
			string slotType;
			weapon.Get("WeaponSlotType", slotType);
			if (slotType.IsEmpty())
				slotType = "primary";

			entry.m_eKind = GDC_ELoadoutCatalogKind.WEAPON;
			entry.m_sKey = slotType;
		}

		return entry;
	}

	//------------------------------------------------------------------------------------------------
	//! \return the lower-case words of a filter
	static array<string> SplitWords(string filter)
	{
		string lower = filter;
		lower.ToLower();
		array<string> words = {};
		lower.Split(" ", words, true);
		return words;
	}

	//------------------------------------------------------------------------------------------------
	protected static bool MatchesWords(notnull GDC_LoadoutCatalogEntry entry, notnull array<string> words)
	{
		foreach (string word : words)
		{
			if (!entry.m_sSearchText.Contains(word))
				return false;
		}

		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Entries of a kind whose key is the given one (any key when empty) and whose path holds every word
	void Find(GDC_ELoadoutCatalogKind kind, string key, notnull array<string> words, notnull array<GDC_LoadoutCatalogEntry> outEntries)
	{
		foreach (GDC_LoadoutCatalogEntry entry : m_aEntries)
		{
			if (entry.m_eKind == kind && (key.IsEmpty() || entry.m_sKey == key) && MatchesWords(entry, words))
				outEntries.Insert(entry);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Items of one of the given types (equipment slots: "BINOCULARS", "WATCH"...); none when the list is empty
	void FindByItemTypes(notnull array<string> itemTypes, notnull array<string> words, notnull array<GDC_LoadoutCatalogEntry> outEntries)
	{
		if (itemTypes.IsEmpty())
			return;

		foreach (GDC_LoadoutCatalogEntry entry : m_aEntries)
		{
			if (entry.m_eKind == GDC_ELoadoutCatalogKind.ITEM && itemTypes.Contains(entry.m_sItemType) && MatchesWords(entry, words))
				outEntries.Insert(entry);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Magazines whose MagazineWell inherits the one of the weapon's first muzzle
	void FindMagazines(ResourceName weapon, notnull array<string> words, notnull array<GDC_LoadoutCatalogEntry> outEntries)
	{
		typename weaponWell = GDC_LoadoutAnalysis.ReadMagazineWell(weapon).ToType();
		if (!weaponWell)
			return;

		foreach (GDC_LoadoutCatalogEntry entry : m_aEntries)
		{
			if (entry.m_eKind != GDC_ELoadoutCatalogKind.MAGAZINE || !MatchesWords(entry, words))
				continue;

			typename magazineWell = entry.m_sKey.ToType();
			if (magazineWell && magazineWell.IsInherited(weaponWell))
				outEntries.Insert(entry);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! The gear of the catalog fitting the slots of the panel, in panel order.
	//! \param character prefab loaded in the panel, read for the area of its worn slots and the item types of its equipment slots
	//! \param limit results kept; outTotal receives how many match
	void Match(
		GDC_ELoadoutCatalogView view,
		ResourceName character,
		notnull array<ref GDC_LoadoutWornSlot> worn,
		notnull array<ref GDC_LoadoutWeaponSlot> weapons,
		notnull array<ref GDC_LoadoutGadgetSlot> gadgets,
		string filter,
		int limit,
		notnull array<ref GDC_LoadoutCatalogMatch> outMatches,
		out int outTotal)
	{
		outMatches.Clear();
		outTotal = 0;
		array<string> words = SplitWords(filter);

		switch (view)
		{
			case GDC_ELoadoutCatalogView.WORN:
			{
				map<string, string> areas = new map<string, string>();
				ReadWornAreas(character, areas);
				foreach (GDC_LoadoutWornSlot wornSlot : worn)
				{
					string area;
					if (!wornSlot || !areas.Find(wornSlot.m_sSlotName, area))
						continue;

					array<GDC_LoadoutCatalogEntry> wornEntries = {};
					Find(GDC_ELoadoutCatalogKind.WORN, area, words, wornEntries);
					AddMatches(view, wornSlot.m_sSlotName, wornSlot.m_sSlotName, wornSlot.m_Prefab, ResourceName.Empty, wornEntries, limit, outMatches, outTotal);
				}

				break;
			}

			case GDC_ELoadoutCatalogView.WEAPONS:
			{
				foreach (GDC_LoadoutWeaponSlot weaponSlot : weapons)
				{
					if (!weaponSlot)
						continue;

					string slotType = GDC_LoadoutAnalysis.GetSlotType(weaponSlot);
					if (slotType.IsEmpty())
						continue;

					array<GDC_LoadoutCatalogEntry> weaponEntries = {};
					Find(GDC_ELoadoutCatalogKind.WEAPON, slotType, words, weaponEntries);
					string label = GDC_LoadoutAnalysis.BaseLabel(weaponSlot.m_sLabel);
					AddMatches(view, weaponSlot.m_sKey, label, weaponSlot.m_Prefab, ResourceName.Empty, weaponEntries, limit, outMatches, outTotal);
				}

				break;
			}

			case GDC_ELoadoutCatalogView.EQUIPMENT:
			{
				map<string, ref array<string>> slotTypes = new map<string, ref array<string>>();
				ReadGadgetTypes(character, slotTypes);
				foreach (GDC_LoadoutGadgetSlot gadgetSlot : gadgets)
				{
					array<string> itemTypes;
					if (!gadgetSlot || !slotTypes.Find(gadgetSlot.m_sSlotName, itemTypes))
						continue;

					array<GDC_LoadoutCatalogEntry> gadgetEntries = {};
					FindByItemTypes(itemTypes, words, gadgetEntries);
					AddMatches(view, gadgetSlot.m_sSlotName, gadgetSlot.m_sSlotName, gadgetSlot.m_Prefab, ResourceName.Empty, gadgetEntries, limit, outMatches, outTotal);
				}

				break;
			}

			case GDC_ELoadoutCatalogView.MAGAZINES:
			{
				foreach (GDC_LoadoutWeaponSlot magazineSlot : weapons)
				{
					if (!magazineSlot || magazineSlot.m_Prefab.IsEmpty() || GDC_LoadoutAnalysis.IsGrenadeSlot(magazineSlot))
						continue;

					array<GDC_LoadoutCatalogEntry> magazineEntries = {};
					FindMagazines(magazineSlot.m_Prefab, words, magazineEntries);
					string magazineLabel = string.Format("%1 %2", GDC_LoadoutAnalysis.BaseLabel(magazineSlot.m_sLabel), GDC_LoadoutUtils.ShortName(magazineSlot.m_Prefab));
					ResourceName defaultMagazine = GDC_LoadoutAnalysis.ReadDefaultMagazine(magazineSlot.m_Prefab);
					AddMatches(view, string.Empty, magazineLabel, ResourceName.Empty, defaultMagazine, magazineEntries, limit, outMatches, outTotal);
				}

				break;
			}

			case GDC_ELoadoutCatalogView.ITEMS:
			{
				array<GDC_LoadoutCatalogEntry> itemEntries = {};
				Find(GDC_ELoadoutCatalogKind.ITEM, string.Empty, words, itemEntries);
				foreach (GDC_LoadoutCatalogEntry itemEntry : itemEntries)
				{
					string itemLabel = itemEntry.m_sItemType;
					if (itemLabel.IsEmpty() || itemLabel == "NONE")
						itemLabel = "Item";

					array<GDC_LoadoutCatalogEntry> single = { itemEntry };
					AddMatches(view, string.Empty, itemLabel, ResourceName.Empty, ResourceName.Empty, single, limit, outMatches, outTotal);
				}

				break;
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	protected static void AddMatches(
		GDC_ELoadoutCatalogView view,
		string target,
		string slotLabel,
		ResourceName current,
		ResourceName preferred,
		notnull array<GDC_LoadoutCatalogEntry> entries,
		int limit,
		notnull array<ref GDC_LoadoutCatalogMatch> outMatches,
		inout int total)
	{
		foreach (GDC_LoadoutCatalogEntry entry : entries)
		{
			total++;
			if (outMatches.Count() >= limit)
				continue;

			array<string> details = {};
			if (entry.m_fWeight > 0)
				details.Insert(entry.m_fWeight.ToString(-1, 2) + " kg");

			if (!current.IsEmpty() && entry.m_Prefab == current)
				details.Insert("current");

			if (!preferred.IsEmpty() && entry.m_Prefab == preferred)
				details.Insert("loaded in the weapon");

			GDC_LoadoutCatalogMatch match = new GDC_LoadoutCatalogMatch();
			match.m_eView = view;
			match.m_sTarget = target;
			match.m_sSlotLabel = slotLabel;
			match.m_Prefab = entry.m_Prefab;
			match.m_sDetails = SCR_StringHelper.Join(", ", details);
			outMatches.Insert(match);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! LoadoutAreaType class of every worn slot of a character prefab, by slot name
	static void ReadWornAreas(ResourceName character, notnull map<string, string> outAreas)
	{
		Resource resource;
		IEntitySource source = LoadSource(character, resource);
		if (!source)
			return;

		int managerIndex = SCR_BaseContainerTools.FindComponentIndex(source, BaseLoadoutManagerComponent);
		if (managerIndex < 0)
			return;

		BaseContainerList slots = source.GetComponent(managerIndex).GetObjectArray("Slots");
		if (!slots)
			return;

		for (int i, count = slots.Count(); i < count; i++)
		{
			BaseContainer slot = slots.Get(i);
			if (!slot || slot.GetName().IsEmpty())
				continue;

			BaseContainer area = slot.GetObject("AreaType");
			if (area)
				outAreas.Set(slot.GetName(), area.GetClassName());
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Item types accepted by every equipment slot of a character prefab (binoculars, watch...), by slot name
	static void ReadGadgetTypes(ResourceName character, notnull map<string, ref array<string>> outTypes)
	{
		Resource resource;
		IEntitySource source = LoadSource(character, resource);
		if (!source)
			return;

		int inventoryIndex = SCR_BaseContainerTools.FindComponentIndex(source, CharacterInventoryStorageComponent);
		if (inventoryIndex < 0)
			return;

		BaseContainerList storages = source.GetComponent(inventoryIndex).GetObjectArray("components");
		if (!storages)
			return;

		for (int storageIndex, storageCount = storages.Count(); storageIndex < storageCount; storageIndex++)
		{
			BaseContainer storage = storages.Get(storageIndex);
			if (!storage)
				continue;

			BaseContainerList slots = storage.GetObjectArray("InitialStorageSlots");
			if (!slots)
				continue;

			for (int slotIndex, slotCount = slots.Count(); slotIndex < slotCount; slotIndex++)
			{
				BaseContainer slot = slots.Get(slotIndex);
				if (!slot || slot.GetName().IsEmpty() || outTypes.Contains(slot.GetName()))
					continue;

				array<string> itemTypes = {};
				GDC_LoadoutStorageTree.ReadTypeList(slot, "AllowedItemTypes", itemTypes);
				outTypes.Set(slot.GetName(), itemTypes);
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	//! \param resource keeps the prefab loaded while its source is read
	protected static IEntitySource LoadSource(ResourceName prefab, out Resource resource)
	{
		if (prefab.IsEmpty())
			return null;

		resource = Resource.Load(prefab);
		if (!resource || !resource.IsValid())
			return null;

		return SCR_BaseContainerTools.FindEntitySource(resource);
	}
}
#endif
