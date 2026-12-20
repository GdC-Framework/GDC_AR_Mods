#ifdef WORKBENCH
//! Loadout of a character prefab, read and checked the way the Loadout Editor shows it. Shared by the Loadout Editor
//! and Check Mission (rules 3.6 to 3.10): one reading of the prefab and one capacity check for both tools.
class GDC_LoadoutAnalysis
{
	static const string NO_SPARE_MAGAZINE = "⚠ NO SPARE MAGAZINE"; //!< GDC_LoadoutUtils.ICON_WARNING
	protected static const string MAGAZINE_WELL = "MagazineWell";
	protected static const string MAGAZINE_TEMPLATE = "MagazineTemplate";
	protected static const string PRIMARY_WEAPON_INDEX = ":0"; //!< key suffix of the primary weapon slot (WeaponSlotIndex 0)

	ref GDC_LoadoutSnapshot m_Snapshot = new GDC_LoadoutSnapshot();
	ref array<ref GDC_LoadoutWornSlot> m_aWorn = {};
	ref array<ref GDC_LoadoutWeaponSlot> m_aWeapons = {};
	ref array<ref GDC_LoadoutGadgetSlot> m_aGadgets = {};
	ref array<ref GDC_LoadoutStorageNode> m_aNodes = {};
	ref array<ref GDC_LoadoutContainer> m_aContainers = {};
	ref array<string> m_aWarnings = {};		//!< every remark, as the editor prints them
	ref array<ref GDC_LoadoutLimitProblem> m_aOverLimit = {};	//!< limits of the storages that keep items from being spawned (capacity, weight, size, type)
	ref array<string> m_aNotOnGear = {};	//!< items targeting a storage that is not on the worn gear
	ref array<ResourceName> m_aMissing = {};	//!< prefabs of the loadout no loaded addon provides
	float m_fMaxWeight;						//!< weight limit of the character's inventory, 0 when none

	//------------------------------------------------------------------------------------------------
	//! \return the analysis of the prefab, null when it cannot be loaded or is not a character
	static GDC_LoadoutAnalysis ReadPrefab(ResourceName prefab)
	{
		Resource resource = Resource.Load(prefab);
		if (!resource || !resource.IsValid())
			return null;

		IEntitySource source = SCR_BaseContainerTools.FindEntitySource(resource);
		if (!source)
			return null;

		GDC_LoadoutAnalysis analysis = new GDC_LoadoutAnalysis();
		if (!analysis.Read(source, prefab))
			return null;

		return analysis;
	}

	//------------------------------------------------------------------------------------------------
	//! Reads the worn gear, weapons, equipment slots and inventory of the prefab, then checks them.
	bool Read(notnull IEntitySource source, ResourceName prefab)
	{
		if (!GDC_LoadoutPrefabIO.Read(source, prefab, m_Snapshot))
			return false;

		m_aWorn.Clear();
		foreach (GDC_LoadoutSlotRef worn : m_Snapshot.m_aWorn)
		{
			m_aWorn.Insert(GDC_LoadoutWornSlot.Create(worn.m_sKey, worn.m_Prefab));
		}

		m_aWeapons.Clear();
		foreach (GDC_LoadoutSlotRef weapon : m_Snapshot.m_aWeapons)
		{
			m_aWeapons.Insert(GDC_LoadoutWeaponSlot.Create(weapon.m_sKey, weapon.m_sLabel, weapon.m_Prefab, weapon.m_sSlotType));
		}

		m_aGadgets.Clear();
		foreach (GDC_LoadoutSlotRef gadget : m_Snapshot.m_aGadgets)
		{
			m_aGadgets.Insert(GDC_LoadoutGadgetSlot.Create(gadget.m_sKey, gadget.m_Prefab));
		}

		GDC_LoadoutStorageTree.CollectNodes(m_aWorn, m_aNodes);
		GDC_LoadoutStorageTree.BuildContainers(m_Snapshot.m_aEntries, m_aNodes, m_aContainers);
		Check(m_aContainers, m_aNodes, m_aWeapons, m_aWarnings, m_aOverLimit, m_aNotOnGear);
		CollectMissingPrefabs(m_Snapshot, m_aMissing);

		m_fMaxWeight = 0;
		int inventoryIndex = SCR_BaseContainerTools.FindComponentIndex(source, CharacterInventoryStorageComponent);
		if (inventoryIndex >= 0)
			source.GetComponent(inventoryIndex).Get("m_fMaxWeight", m_fMaxWeight);

		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! \return weight of the worn gear, the weapons, the equipment slots and the inventory items, in kg; unknown weights
	//! count as 0 (the pouches attached to the gear are not counted)
	float GetTotalWeight()
	{
		float worn, weapons, equipment, inventory;
		return ComputeWeights(m_aWorn, m_aWeapons, m_aGadgets, m_aContainers, new GDC_LoadoutItemCache(), worn, weapons, equipment, inventory);
	}

	//------------------------------------------------------------------------------------------------
	//! Weight of a loadout by part, in kg; unknown weights count as 0 (the pouches attached to the gear are not counted).
	//! Shared by GetTotalWeight (Check Mission rule 3.9) and the Summary of the Loadout Editor.
	//! \return total weight
	static float ComputeWeights(
		notnull array<ref GDC_LoadoutWornSlot> wornSlots,
		notnull array<ref GDC_LoadoutWeaponSlot> weaponSlots,
		notnull array<ref GDC_LoadoutGadgetSlot> gadgetSlots,
		notnull array<ref GDC_LoadoutContainer> containers,
		notnull GDC_LoadoutItemCache cache,
		out float worn,
		out float weapons,
		out float equipment,
		out float inventory)
	{
		worn = 0;
		weapons = 0;
		equipment = 0;
		inventory = 0;
		foreach (GDC_LoadoutWornSlot wornSlot : wornSlots)
		{
			if (wornSlot)
				worn += Math.Max(cache.Get(wornSlot.m_Prefab).m_fWeight, 0);
		}

		foreach (GDC_LoadoutWeaponSlot weaponSlot : weaponSlots)
		{
			if (weaponSlot)
				weapons += Math.Max(cache.Get(weaponSlot.m_Prefab).m_fWeight, 0);
		}

		foreach (GDC_LoadoutGadgetSlot gadgetSlot : gadgetSlots)
		{
			if (gadgetSlot)
				equipment += Math.Max(cache.Get(gadgetSlot.m_Prefab).m_fWeight, 0);
		}

		foreach (GDC_LoadoutContainer container : containers)
		{
			if (container)
				inventory += cache.UsedWeight(container);
		}

		return worn + weapons + equipment + inventory;
	}

	//------------------------------------------------------------------------------------------------
	//! Prefabs used by the loadout (worn gear, weapons, equipment slots, inventory items) that cannot be loaded: their
	//! addon is not loaded, or the reference is broken (file removed or renamed in a mod).
	static void CollectMissingPrefabs(notnull GDC_LoadoutSnapshot snapshot, notnull array<ResourceName> outMissing)
	{
		array<ResourceName> used = {};
		foreach (GDC_LoadoutSlotRef worn : snapshot.m_aWorn)
		{
			used.Insert(worn.m_Prefab);
		}

		foreach (GDC_LoadoutSlotRef weapon : snapshot.m_aWeapons)
		{
			used.Insert(weapon.m_Prefab);
		}

		foreach (GDC_LoadoutSlotRef gadget : snapshot.m_aGadgets)
		{
			used.Insert(gadget.m_Prefab);
		}

		foreach (GDC_LoadoutEntryRef entry : snapshot.m_aEntries)
		{
			if (entry.m_bEnabled)
				used.InsertAll(entry.m_aPrefabs);
		}

		outMissing.Clear();
		foreach (ResourceName candidate : used)
		{
			if (candidate.IsEmpty() || outMissing.Contains(candidate))
				continue;

			Resource resource = Resource.Load(candidate);
			if (!resource || !resource.IsValid())
				outMissing.Insert(candidate);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Missing prefabs (see CollectMissingPrefabs) still worn in the given gear. Their storages cannot be read, so the
	//! inventory cannot be written safely. Other missing prefabs (weapon, equipment, inventory item) only stay as they are.
	static void CollectMissingWorn(
		notnull array<ResourceName> missing,
		notnull array<ref GDC_LoadoutWornSlot> worn,
		notnull array<ResourceName> outWorn)
	{
		outWorn.Clear();
		foreach (GDC_LoadoutWornSlot slot : worn)
		{
			if (slot && !slot.m_Prefab.IsEmpty() && missing.Contains(slot.m_Prefab) && !outWorn.Contains(slot.m_Prefab))
				outWorn.Insert(slot.m_Prefab);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Missing prefabs (see CollectMissingPrefabs) still used by the given loadout: worn gear, weapons, equipment slots
	//! and inventory items. The panel may no longer use some of the prefabs that were missing at Load.
	static void CollectMissingInUse(
		notnull array<ResourceName> missing,
		notnull array<ref GDC_LoadoutWornSlot> worn,
		notnull array<ref GDC_LoadoutWeaponSlot> weapons,
		notnull array<ref GDC_LoadoutGadgetSlot> gadgets,
		notnull array<ref GDC_LoadoutContainer> containers,
		notnull array<ResourceName> outInUse)
	{
		outInUse.Clear();
		if (missing.IsEmpty())
			return;

		array<ResourceName> used = {};
		foreach (GDC_LoadoutWornSlot wornSlot : worn)
		{
			if (wornSlot)
				used.Insert(wornSlot.m_Prefab);
		}

		foreach (GDC_LoadoutWeaponSlot weapon : weapons)
		{
			if (weapon)
				used.Insert(weapon.m_Prefab);
		}

		foreach (GDC_LoadoutGadgetSlot gadget : gadgets)
		{
			if (gadget)
				used.Insert(gadget.m_Prefab);
		}

		foreach (GDC_LoadoutContainer container : containers)
		{
			if (!container)
				continue;

			foreach (GDC_LoadoutItem item : container.m_aItems)
			{
				if (item && item.m_iCount > 0)
					used.Insert(item.m_Prefab);
			}
		}

		foreach (ResourceName prefab : used)
		{
			if (!prefab.IsEmpty() && missing.Contains(prefab) && !outInUse.Contains(prefab))
				outInUse.Insert(prefab);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! \return spare magazines of the primary weapon in the inventory; -1 without a primary weapon or when it takes
	//! no magazine (single-shot launcher, unknown weapon)
	int GetPrimarySpareMagazines()
	{
		return CountSpareMagazines(FindPrimaryWeapon(m_aWeapons), m_aContainers, new map<string, string>());
	}

	//------------------------------------------------------------------------------------------------
	//! \return whether the character starts with this exact prefab: worn, in a weapon or equipment slot, or in the
	//! inventory (an inherited prefab does not count)
	bool Carries(ResourceName prefab)
	{
		foreach (GDC_LoadoutWornSlot worn : m_aWorn)
		{
			if (worn && worn.m_Prefab == prefab)
				return true;
		}

		foreach (GDC_LoadoutWeaponSlot weapon : m_aWeapons)
		{
			if (weapon && weapon.m_Prefab == prefab)
				return true;
		}

		foreach (GDC_LoadoutGadgetSlot gadget : m_aGadgets)
		{
			if (gadget && gadget.m_Prefab == prefab)
				return true;
		}

		foreach (GDC_LoadoutContainer container : m_aContainers)
		{
			if (!container)
				continue;

			foreach (GDC_LoadoutItem item : container.m_aItems)
			{
				if (item && item.m_iCount > 0 && item.m_Prefab == prefab)
					return true;
			}
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! \return the primary weapon, empty without one
	ResourceName GetPrimaryWeapon()
	{
		GDC_LoadoutWeaponSlot primary = FindPrimaryWeapon(m_aWeapons);
		if (!primary)
			return ResourceName.Empty;

		return primary.m_Prefab;
	}

	//------------------------------------------------------------------------------------------------
	//! Capacity check of every container (labels and warnings) and spare magazine count of the primary weapon (its
	//! label, a warning when there is none). The Loadout Editor runs it after every change.
	//! \param outOverLimit receives the limits that keep items from being spawned (may be null)
	//! \param outNotOnGear receives the warnings of the items targeting a storage not on the gear (may be null)
	static void Check(
		notnull array<ref GDC_LoadoutContainer> containers,
		notnull array<ref GDC_LoadoutStorageNode> nodes,
		notnull array<ref GDC_LoadoutWeaponSlot> weapons,
		notnull array<string> outWarnings,
		array<ref GDC_LoadoutLimitProblem> outOverLimit,
		array<string> outNotOnGear = null)
	{
		outWarnings.Clear();
		if (outOverLimit)
			outOverLimit.Clear();

		if (outNotOnGear)
			outNotOnGear.Clear();

		GDC_LoadoutStorageTree.UpdateLabels(containers, nodes, new GDC_LoadoutItemCache(), outWarnings, outOverLimit, outNotOnGear);

		map<string, string> wells = new map<string, string>();
		foreach (GDC_LoadoutWeaponSlot weapon : weapons)
		{
			if (!weapon)
				continue;

			string label = BaseLabel(weapon.m_sLabel);
			if (weapon == FindPrimaryWeapon(weapons))
			{
				int spare = CountSpareMagazines(weapon, containers, wells);
				if (spare == 0)
				{
					label += GDC_LoadoutUtils.SEPARATOR + NO_SPARE_MAGAZINE;
					outWarnings.Insert(string.Format("%1: no spare magazine for %2 in the inventory.", BaseLabel(weapon.m_sLabel), GDC_LoadoutUtils.ShortName(weapon.m_Prefab)));
				}
				else if (spare > 0)
				{
					label += GDC_LoadoutUtils.SEPARATOR + SpareMagazinesText(spare);
				}
			}

			weapon.m_sLabel = label;
		}
	}

	//------------------------------------------------------------------------------------------------
	//! \return whether the slot is the primary weapon slot (weapon slot index 0), filled or not
	static bool IsPrimarySlot(notnull GDC_LoadoutWeaponSlot weapon)
	{
		return weapon.m_sKey.EndsWith(PRIMARY_WEAPON_INDEX) && !IsGrenadeSlot(weapon);
	}

	//------------------------------------------------------------------------------------------------
	//! \return whether the slot holds grenades or throwables (CharacterGrenadeSlotComponent)
	static bool IsGrenadeSlot(notnull GDC_LoadoutWeaponSlot weapon)
	{
		string className = weapon.m_sKey;
		int separator = className.IndexOf(":");
		if (separator >= 0)
			className = className.Substring(0, separator);

		typename slotType = className.ToType();
		return slotType && slotType.IsInherited(CharacterGrenadeSlotComponent);
	}

	//------------------------------------------------------------------------------------------------
	//! \return WeaponSlotType of the slot ("primary", "secondary", "grenade"...), as read from the prefab by
	//! GDC_LoadoutPrefabIO.ReadWeapons
	static string GetSlotType(notnull GDC_LoadoutWeaponSlot weapon)
	{
		return weapon.m_sSlotType;
	}

	//------------------------------------------------------------------------------------------------
	//! \param spare spare magazines of a weapon, as CountSpareMagazines gives them
	//! \return "6 spare magazines", "1 spare magazine", "no spare magazine", or "takes no magazine" for -1
	static string SpareMagazinesText(int spare)
	{
		if (spare < 0)
			return "takes no magazine";

		if (spare == 0)
			return "no spare magazine";

		if (spare == 1)
			return "1 spare magazine";

		return string.Format("%1 spare magazines", spare);
	}

	//------------------------------------------------------------------------------------------------
	//! \return class of the MagazineWell of a magazine, or of the first muzzle of a weapon; empty if none
	static string ReadMagazineWell(ResourceName prefab)
	{
		if (prefab.IsEmpty())
			return string.Empty;

		return GetWell(prefab, new map<string, string>());
	}

	//------------------------------------------------------------------------------------------------
	//! \return whether the magazine fits the weapon: its MagazineWell inherits the one of the weapon's first muzzle
	static bool MagazineFits(ResourceName magazine, ResourceName weapon)
	{
		typename weaponWell = ReadMagazineWell(weapon).ToType();
		typename magazineWell = ReadMagazineWell(magazine).ToType();
		return weaponWell && magazineWell && magazineWell.IsInherited(weaponWell);
	}

	//------------------------------------------------------------------------------------------------
	//! \return the magazine a weapon is loaded with (MagazineTemplate of its first muzzle), empty if none
	static ResourceName ReadDefaultMagazine(ResourceName weapon)
	{
		if (weapon.IsEmpty())
			return ResourceName.Empty;

		Resource resource = Resource.Load(weapon);
		if (!resource || !resource.IsValid())
			return ResourceName.Empty;

		IEntitySource source = SCR_BaseContainerTools.FindEntitySource(resource);
		if (!source)
			return ResourceName.Empty;

		for (int i = 0, count = source.GetComponentCount(); i < count; i++)
		{
			ResourceName magazine = FindMagazineTemplate(source.GetComponent(i));
			if (!magazine.IsEmpty())
				return magazine;
		}

		return ResourceName.Empty;
	}

	//------------------------------------------------------------------------------------------------
	//! Depth first in the container and its sub-components ("components"), in their order, like FindWell.
	protected static ResourceName FindMagazineTemplate(BaseContainer container)
	{
		if (!container)
			return ResourceName.Empty;

		if (container.GetVarIndex(MAGAZINE_TEMPLATE) >= 0)
		{
			ResourceName magazine;
			container.Get(MAGAZINE_TEMPLATE, magazine);
			if (!magazine.IsEmpty())
				return magazine;
		}

		if (container.GetVarIndex("components") < 0)
			return ResourceName.Empty;

		BaseContainerList children = container.GetObjectArray("components");
		if (!children)
			return ResourceName.Empty;

		for (int c = 0, count = children.Count(); c < count; c++)
		{
			ResourceName found = FindMagazineTemplate(children.Get(c));
			if (!found.IsEmpty())
				return found;
		}

		return ResourceName.Empty;
	}

	//------------------------------------------------------------------------------------------------
	//! \return the label without what Check appended ("Weapon slot 0 (primary)")
	static string BaseLabel(string label)
	{
		int separator = label.IndexOf(GDC_LoadoutUtils.SEPARATOR);
		if (separator < 0)
			return label;

		return label.Substring(0, separator);
	}

	//------------------------------------------------------------------------------------------------
	//! \return the weapon slot of index 0 holding a weapon, null if none
	protected static GDC_LoadoutWeaponSlot FindPrimaryWeapon(notnull array<ref GDC_LoadoutWeaponSlot> weapons)
	{
		foreach (GDC_LoadoutWeaponSlot weapon : weapons)
		{
			if (weapon && !weapon.m_Prefab.IsEmpty() && weapon.m_sKey.EndsWith(PRIMARY_WEAPON_INDEX))
				return weapon;
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	//! A magazine fits when its MagazineWell class inherits the one of the weapon's first muzzle.
	//! \return number of fitting magazines in the containers, -1 when there is no weapon or it takes no magazine
	static int CountSpareMagazines(GDC_LoadoutWeaponSlot weapon, notnull array<ref GDC_LoadoutContainer> containers, notnull map<string, string> wells)
	{
		if (!weapon)
			return -1;

		typename weaponWell = GetWell(weapon.m_Prefab, wells).ToType();
		if (!weaponWell)
			return -1;

		int count;
		foreach (GDC_LoadoutContainer container : containers)
		{
			if (!container)
				continue;

			foreach (GDC_LoadoutItem item : container.m_aItems)
			{
				if (!item || item.m_iCount <= 0)
					continue;

				typename itemWell = GetWell(item.m_Prefab, wells).ToType();
				if (itemWell && itemWell.IsInherited(weaponWell))
					count += item.m_iCount;
			}
		}

		return count;
	}

	//------------------------------------------------------------------------------------------------
	//! Takes magazines fitting the weapon out of the containers, from the last container of the panel and its last
	//! items: an entry is removed once empty.
	//! \param count magazines to take
	//! \return magazines taken, fewer than count when the containers hold fewer
	static int TakeSpareMagazines(GDC_LoadoutWeaponSlot weapon, notnull array<ref GDC_LoadoutContainer> containers, int count, notnull map<string, string> wells)
	{
		if (!weapon || count <= 0)
			return 0;

		typename weaponWell = GetWell(weapon.m_Prefab, wells).ToType();
		if (!weaponWell)
			return 0;

		int taken = 0;
		for (int c = containers.Count() - 1; c >= 0 && taken < count; c--)
		{
			GDC_LoadoutContainer container = containers[c];
			if (!container || !container.m_aItems)
				continue;

			for (int i = container.m_aItems.Count() - 1; i >= 0 && taken < count; i--)
			{
				GDC_LoadoutItem item = container.m_aItems[i];
				if (!item || item.m_iCount <= 0)
					continue;

				typename itemWell = GetWell(item.m_Prefab, wells).ToType();
				if (!itemWell || !itemWell.IsInherited(weaponWell))
					continue;

				int copies = item.m_iCount;
				if (copies > count - taken)
					copies = count - taken;

				item.m_iCount -= copies;
				taken += copies;
				if (item.m_iCount <= 0)
					container.m_aItems.RemoveOrdered(i);
			}
		}

		return taken;
	}

	//------------------------------------------------------------------------------------------------
	//! \return class of the first MagazineWell of the prefab (a magazine's, or the first muzzle of a weapon), empty if
	//! none; read once per prefab
	protected static string GetWell(ResourceName prefab, notnull map<string, string> wells)
	{
		string well;
		if (wells.Find(prefab, well))
			return well;

		Resource resource = Resource.Load(prefab);
		if (resource && resource.IsValid())
		{
			IEntitySource source = SCR_BaseContainerTools.FindEntitySource(resource);
			if (source)
			{
				for (int i = 0, count = source.GetComponentCount(); i < count && well.IsEmpty(); i++)
				{
					well = FindWell(source.GetComponent(i));
				}
			}
		}

		wells.Insert(prefab, well);
		return well;
	}

	//------------------------------------------------------------------------------------------------
	//! Depth first in the container and its sub-components ("components"), in their order.
	protected static string FindWell(BaseContainer container)
	{
		if (container.GetVarIndex(MAGAZINE_WELL) >= 0)
		{
			BaseContainer well = container.GetObject(MAGAZINE_WELL);
			if (well)
				return well.GetClassName();
		}

		if (container.GetVarIndex("components") < 0)
			return string.Empty;

		BaseContainerList children = container.GetObjectArray("components");
		if (!children)
			return string.Empty;

		for (int c = 0, count = children.Count(); c < count; c++)
		{
			BaseContainer child = children.Get(c);
			if (!child)
				continue;

			string found = FindWell(child);
			if (!found.IsEmpty())
				return found;
		}

		return string.Empty;
	}
}
#endif
