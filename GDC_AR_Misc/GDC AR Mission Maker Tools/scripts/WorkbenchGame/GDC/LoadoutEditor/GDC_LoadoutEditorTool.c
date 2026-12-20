#ifdef WORKBENCH
//! World Editor tool editing the loadout of a character prefab (vanilla, RHS, GDC...).
//! Only prefabs stored as files in an editable project can be modified; prefabs of packed mods and of the base game are read-only.
[WorkbenchToolAttribute(
	name: "GDC Loadout Editor",
	description: "Edit the loadout of a character prefab: clothing, weapons, equipment slots and inventory.\n1. Pick a character prefab in 'Character' and press 'Load'\n2. Edit, press 'Apply', then save with the Workbench",
	wbModules: { "WorldEditor" },
	awesomeFontCode: 0xF0F2)] // fa-suitcase; a custom icon cannot be shipped: the raw PNG is not packed and an .edds is not accepted
class GDC_LoadoutEditorTool : WorldEditorTool
{
	[Attribute(desc: "Character prefab to edit. Press 'Load' after picking it.", uiwidget: UIWidgets.ResourcePickerThumbnail, params: "et", category: "Character")]
	protected ResourceName m_Prefab;

	[Attribute(desc: "Clothing slots of the character, read from the prefab", category: "Worn")]
	protected ref array<ref GDC_LoadoutWornSlot> m_aWorn;

	[Attribute(desc: "Weapon and grenade slots of the character, read from the prefab", category: "Weapons")]
	protected ref array<ref GDC_LoadoutWeaponSlot> m_aWeapons;

	[Attribute(desc: "Equipment slots of the character inventory (binoculars, watch...)", category: "Equipment")]
	protected ref array<ref GDC_LoadoutGadgetSlot> m_aGadgets;

	[Attribute(desc: "Inventory, one container per storage of the worn gear. Press 'Refresh Containers' after changing clothing.", category: "Inventory")]
	protected ref array<ref GDC_LoadoutContainer> m_aContainers;

	[Attribute(desc: "Items to spread over the storages by 'Distribute Items'. The list is emptied once they are placed.", category: "Automatic Distribution")]
	protected ref array<ref GDC_LoadoutItem> m_aItemsToDistribute;

	[Attribute(defvalue: "Vest,ArmoredVest,Jacket,Pants,Back", desc: "Gear filled first by 'Distribute Items', comma-separated slot names. Other storages come after.", category: "Automatic Distribution")]
	protected string m_sDistributionOrder;

	[Attribute(desc: "Weight and fill of the loadout, updated by every button. Under each gear: its own weight + the weight it carries, then its fill. Press 'Refresh Containers' after editing the panel by hand.", category: "Summary")]
	protected ref array<ref GDC_LoadoutSummaryLine> m_aSummary;

	[Attribute(defvalue: "0", uiwidget: UIWidgets.ComboBox, desc: "What 'Search Catalog' lists: gear fitting the worn slots, weapon slots or equipment slots of the character, magazines fitting its weapons, or any other item.", enums: ParamEnumArray.FromEnum(GDC_ELoadoutCatalogView), category: "Catalog")]
	protected GDC_ELoadoutCatalogView m_eCatalogView;

	[Attribute(desc: "Words the prefab path must contain, separated by spaces (e.g. 'alice', 'm16 tracer'). Empty lists everything that fits.", category: "Catalog")]
	protected string m_sCatalogFilter;

	[Attribute(defvalue: "Prefabs/Characters,Prefabs/Weapons,Prefabs/Items", desc: "Folders scanned in every loaded addon, comma-separated", category: "Catalog")]
	protected string m_sCatalogFolders;

	[Attribute(defvalue: "0", desc: "Scan the addons again at the next search, for prefabs created or addons loaded since the last scan (the scan is kept for the Workbench session)", category: "Catalog")]
	protected bool m_bCatalogRescan;

	[Attribute(desc: "Results of 'Search Catalog'. Tick 'Use' on the ones wanted, then press 'Use Picked'.", category: "Catalog")]
	protected ref array<ref GDC_LoadoutCatalogPick> m_aCatalog;

	[Attribute(desc: "Character prefabs receiving the loadout of the panel with 'Copy To Targets'", uiwidget: UIWidgets.ResourcePickerThumbnail, params: "et", category: "Copy")]
	protected ref array<ResourceName> m_aCopyTargets;

	[Attribute(defvalue: "1", desc: "Copy the clothing (worn slots)", category: "Copy")]
	protected bool m_bCopyWorn;

	[Attribute(defvalue: "1", desc: "Copy the weapons and throwables (weapon slots)", category: "Copy")]
	protected bool m_bCopyWeapons;

	[Attribute(defvalue: "1", desc: "Copy the equipment slots (binoculars, watch...)", category: "Copy")]
	protected bool m_bCopyEquipment;

	[Attribute(defvalue: "1", desc: "Replace the inventory of the targets by the one of the panel. Unticked, the targets keep their items (moved to the new gear when their storage disappears).", category: "Copy")]
	protected bool m_bCopyInventory;

	//! Most catalog results shown in the panel; how many fit in all is printed
	protected static const int CATALOG_LIMIT = 150;

	//! Inventory entries left empty are removed (only those defined in the edited prefab itself; inherited ones are emptied).
	protected static const bool REMOVE_EMPTY_ENTRIES = true;

	protected ref GDC_LoadoutSnapshot m_LoadedSnapshot;
	protected ref array<ref GDC_LoadoutStorageNode> m_aNodes = {};
	protected ref array<string> m_aWarnings = {};

	//! Prefab resource kept loaded during Apply, so that its entity source stays valid while it is written.
	protected ref Resource m_WriteResource;

	//! Progress dialog shown during Apply, closed when released.
	protected ref WBProgressDialog m_Progress;

	//! Set by the last Apply when it actually changed the prefab, to remind the user to save.
	protected bool m_bPrefabModified;

	//! Prefabs of the loaded loadout that cannot be loaded (missing addon).
	protected ref array<ResourceName> m_aMissingPrefabs = {};

	// Hidden state of the panel entries (slot keys, container bindings), kept on the tool because the Workbench
	// may rebuild the panel objects without their hidden fields. Parallel to the panel arrays, by position.
	protected ref array<string> m_aWornKeys = {};
	protected ref array<string> m_aWeaponKeys = {};
	protected ref array<string> m_aWeaponLabels = {};
	protected ref array<string> m_aWeaponSlotTypes = {};
	protected ref array<string> m_aGadgetKeys = {};
	protected ref array<ref GDC_LoadoutContainer> m_aContainerBindings = {};

	//! Set once the "panel changed" dialog was shown: the next refusals only write to the console. Cleared when the
	//! panel matches the loaded prefab again (Load, or a button that succeeds).
	protected bool m_bPanelChangeShown;

	// Hidden state of the catalog results, by position: view, slot (worn slot name, weapon slot key, equipment slot name), title parts.
	protected ref array<int> m_aCatalogViews = {};
	protected ref array<string> m_aCatalogTargets = {};
	protected ref array<string> m_aCatalogLabels = {};
	protected ref array<string> m_aCatalogDetails = {};
	protected ref array<ResourceName> m_aCatalogPrefabs = {};

	//! Weight limit of the loaded character's inventory, 0 when none.
	protected float m_fMaxWeight;

	//! Prefab that failed to load, not retried until the field changes.
	protected ResourceName m_FailedPrefab;

	//------------------------------------------------------------------------------------------------
	// Automatic loading
	// The Workbench does not notify tools of property changes, so the Character field is also checked
	// when the mouse enters or moves over the viewport.
	//------------------------------------------------------------------------------------------------

	override void OnActivate()
	{
		SyncWithField();
	}

	override void OnEnterEvent()
	{
		SyncWithField();
	}

	override void OnMouseMoveEvent(float x, float y)
	{
		SyncWithField();
	}

	//! Loads the prefab picked in the Character field when it differs from the one shown in the panel.
	protected void SyncWithField()
	{
		if (m_Prefab.IsEmpty() || m_Prefab == m_FailedPrefab)
			return;

		if (m_LoadedSnapshot && m_LoadedSnapshot.m_Prefab == m_Prefab)
			return;

		LoadPrefab(m_Prefab);
	}

	//------------------------------------------------------------------------------------------------
	// Buttons
	//------------------------------------------------------------------------------------------------

	//! Reads the picked prefab, discarding the changes not applied.
	[ButtonAttribute("Load")]
	protected void Load()
	{
		m_FailedPrefab = ResourceName.Empty;
		LoadPrefab(m_Prefab);
	}

	//! Adapts the containers to the clothing in the panel. Items whose storage is no longer worn are moved
	//! to 'Items To Distribute'; this happens only here, never implicitly before another action.
	[ButtonAttribute("Refresh Containers")]
	protected void RefreshContainers()
	{
		if (!PreparePanel())
			return;

		if (!m_aItemsToDistribute)
			m_aItemsToDistribute = {};

		array<string> moved = {};
		if (!HasMissingWorn())
		{
			GDC_LoadoutStorageTree.Remap(m_aContainers, m_aNodes, m_aItemsToDistribute, moved);
		}
		else
		{
			// gear that cannot be loaded looks absent: its items are kept where they are instead of being moved
			GDC_LoadoutStorageTree.Remap(m_aContainers, m_aNodes, null, moved);
			Print("[GDC LoadoutEditor] some worn gear of this loadout cannot be loaded (missing addon or broken reference), so no item was moved to 'Items To Distribute'.", LogLevel.WARNING);
		}
		UpdateLabels();
		StoreBindings();
		UpdatePropertyPanel();

		foreach (string line : moved)
		{
			Print("[GDC LoadoutEditor] " + line, LogLevel.WARNING);
		}

		PrintWarnings("containers refreshed for the clothing in the panel.");
	}

	//! Empties every inventory container of the panel, typically before 'Distribute Items'. Nothing is written before 'Apply'.
	[ButtonAttribute("Clear Inventory")]
	protected void ClearInventory()
	{
		if (!PreparePanel())
			return;

		int itemCount;
		foreach (GDC_LoadoutContainer counted : m_aContainers)
		{
			if (counted)
				itemCount += counted.CountItems();
		}

		if (itemCount == 0)
		{
			Print("[GDC LoadoutEditor] the inventory is already empty.");
			return;
		}

		string question = string.Format("Remove all %1 items from the inventory of %2?\n\nNothing is written to the prefab before 'Apply'; 'Load' restores the inventory until then.", itemCount, GDC_LoadoutUtils.ShortName(m_Prefab));
		if (Workbench.ScriptDialog("GDC Loadout Editor - clear inventory", GDC_LoadoutUtils.DialogText(GDC_LoadoutUtils.DIALOG_QUESTION, question), new GDC_LoadoutClearDialog()) == 0)
			return;

		int removed;
		foreach (GDC_LoadoutContainer container : m_aContainers)
		{
			if (!container)
				continue;

			removed += container.CountItems();
			container.m_aItems.Clear();
		}

		UpdateLabels();
		StoreBindings();
		UpdatePropertyPanel();
		Print(string.Format("[GDC LoadoutEditor] %1 items removed from the inventory. Fill 'Items To Distribute' and press 'Distribute Items', then 'Apply'. Press 'Load' to cancel.", removed));
	}

	[ButtonAttribute("Distribute Items")]
	protected void DistributeItems()
	{
		if (!m_aItemsToDistribute || m_aItemsToDistribute.IsEmpty())
		{
			Print("[GDC LoadoutEditor] add items to 'Items To Distribute' first.", LogLevel.WARNING);
			return;
		}

		if (!PreparePanel())
			return;

		GDC_LoadoutItemCache itemCache = new GDC_LoadoutItemCache();
		array<string> report = {};
		GDC_LoadoutStorageTree.Distribute(m_aItemsToDistribute, m_aContainers, m_aNodes, m_sDistributionOrder, itemCache, report);
		m_aItemsToDistribute.Clear();

		UpdateLabels();
		StoreBindings();
		UpdatePropertyPanel();

		foreach (string line : report)
		{
			Print("[GDC LoadoutEditor] " + line, LogLevel.WARNING);
		}

		PrintWarnings("items distributed. Review the containers, then press 'Apply'.");
	}

	//! Moves the items beyond the limits of their storage, and those aimed at gear that holds nothing itself (ALICE belt),
	//! to storages with room, following 'Distribution Order'. Items that fit nowhere go to 'Items To Distribute'.
	//! Storages within their limits are not touched.
	[ButtonAttribute("Fix Overflow")]
	protected void FixOverflow()
	{
		if (!PreparePanel())
			return;

		if (!m_aItemsToDistribute)
			m_aItemsToDistribute = {};

		GDC_LoadoutItemCache itemCache = new GDC_LoadoutItemCache();
		array<string> report = {};
		int unplaced;
		int taken = GDC_LoadoutStorageTree.FixOverflow(m_aContainers, m_aNodes, m_sDistributionOrder, itemCache, m_aItemsToDistribute, report, unplaced);

		UpdateLabels();
		StoreBindings();
		UpdatePropertyPanel();

		foreach (string line : report)
		{
			Print("[GDC LoadoutEditor] " + line);
		}

		if (unplaced > 0)
			Print(string.Format("[GDC LoadoutEditor] %1 items fit in no storage and wait in 'Items To Distribute': remove some, or change the gear and press 'Distribute Items'.", unplaced), LogLevel.WARNING);

		float wornWeight, weaponsWeight, equipmentWeight, inventoryWeight;
		float total = GDC_LoadoutAnalysis.ComputeWeights(m_aWorn, m_aWeapons, m_aGadgets, m_aContainers, itemCache, wornWeight, weaponsWeight, equipmentWeight, inventoryWeight);
		if (m_fMaxWeight > 0 && total > m_fMaxWeight)
		{
			float over = total - m_fMaxWeight;
			Print(string.Format("[GDC LoadoutEditor] the character is still %1 kg over its weight limit: moving items does not lower it, remove some.", over.ToString(-1, 1)), LogLevel.WARNING);
		}

		if (taken == 0)
			PrintWarnings("no storage over its limits: nothing moved.");
		else
			PrintWarnings(string.Format("%1 items moved out of storages over their limits. Review the containers, then press 'Apply'.", taken));
	}

	//! Sets the spare magazines of each weapon to the counts asked in a dialog, whose fields open with those in the
	//! inventory now. A raised count adds the missing magazines, the one the weapon is loaded with, spread like
	//! 'Distribute Items'; a lowered count removes the extra ones, from the last containers first.
	[ButtonAttribute("Manage Magazines")]
	protected void ManageMagazines()
	{
		if (!PreparePanel())
			return;

		// the weapons and their spare magazines in the inventory now, shown in the dialog then set to the counts asked
		array<GDC_LoadoutWeaponSlot> armed = {};
		array<int> spares = {};
		map<string, string> wells = new map<string, string>();
		foreach (GDC_LoadoutWeaponSlot slot : m_aWeapons)
		{
			if (!slot || slot.m_Prefab.IsEmpty() || GDC_LoadoutAnalysis.IsGrenadeSlot(slot))
				continue;

			armed.Insert(slot);
			spares.Insert(GDC_LoadoutAnalysis.CountSpareMagazines(slot, m_aContainers, wells));
		}

		if (armed.IsEmpty())
		{
			Print("[GDC LoadoutEditor] the character has no weapon: no magazine to manage.", LogLevel.WARNING);
			return;
		}

		GDC_LoadoutMagazinesDialog dialog = new GDC_LoadoutMagazinesDialog();
		dialog.SetCarried(armed, spares);
		GDC_LoadoutMagazinesDialog opened = new GDC_LoadoutMagazinesDialog();
		opened.SetCarried(armed, spares);
		array<string> carriedLines = {};
		GDC_LoadoutMagazinesDialog.CarriedLines(armed, spares, carriedLines);
		string question = string.Format("Spare magazines wanted for each weapon of %1. The fields show those in the inventory now:\n%2\n\nRaise a count to add the missing ones, with the magazine the weapon is loaded with. Lower it to remove the extra ones, from the last containers first.\n\nAfter typing a number, leave the field (Tab, or click another field) before 'OK': Workbench takes the number only then.", GDC_LoadoutUtils.ShortName(m_Prefab), SCR_StringHelper.Join("\n", carriedLines));
		if (Workbench.ScriptDialog("GDC Loadout Editor - manage magazines", GDC_LoadoutUtils.DialogText(GDC_LoadoutUtils.DIALOG_QUESTION, question), dialog) == 0)
			return;

		// a number typed and not committed (the field still focused on 'OK') comes back as the field opened
		if (!dialog.HasChanged(opened))
		{
			Print("[GDC LoadoutEditor] no count changed: no magazine added or removed. A number typed in a field counts only once the field is left (Tab, or a click on another field) before 'OK'.", LogLevel.WARNING);
			return;
		}

		array<ref GDC_LoadoutItem> toPlace = {};
		array<string> report = {};
		int removed = 0;
		foreach (int index, GDC_LoadoutWeaponSlot weapon : armed)
		{
			// a field left as it opened changes nothing, even for a weapon of Others carrying another count than it shows
			string field = GDC_LoadoutMagazinesDialog.FieldOf(weapon);
			int wanted = dialog.GetWanted(field);
			if (wanted == opened.GetWanted(field))
				continue;

			int carried = spares[index];
			string weaponName = GDC_LoadoutUtils.ShortName(weapon.m_Prefab);
			if (carried < 0)
			{
				if (wanted > 0)
					report.Insert(string.Format("%1 takes no magazine.", weaponName));

				continue;
			}

			if (wanted < carried)
			{
				int taken = GDC_LoadoutAnalysis.TakeSpareMagazines(weapon, m_aContainers, carried - wanted, wells);
				removed += taken;
				string removedText = "1 magazine";
				if (taken != 1)
					removedText = string.Format("%1 magazines", taken);

				report.Insert(string.Format("%1: %2 removed (%3).", weaponName, removedText, GDC_LoadoutAnalysis.SpareMagazinesText(carried - taken)));
				continue;
			}

			if (wanted == carried)
				continue;

			ResourceName magazine = FindMagazineFor(weapon.m_Prefab);
			if (magazine.IsEmpty())
			{
				report.Insert(string.Format("%1 has no default magazine: pick one with the Catalog (view MAGAZINES).", weaponName));
				continue;
			}

			toPlace.Insert(GDC_LoadoutItem.Create(magazine, wanted - carried));
			report.Insert(string.Format("%1: %2 x %3 added (%4).", weaponName, wanted - carried, GDC_LoadoutUtils.ShortName(magazine), GDC_LoadoutAnalysis.SpareMagazinesText(wanted)));
		}

		if (!toPlace.IsEmpty())
			GDC_LoadoutStorageTree.Distribute(toPlace, m_aContainers, m_aNodes, m_sDistributionOrder, new GDC_LoadoutItemCache(), report);

		UpdateLabels();
		StoreBindings();
		UpdatePropertyPanel();

		foreach (string line : report)
		{
			Print("[GDC LoadoutEditor] " + line);
		}

		if (toPlace.IsEmpty() && removed == 0)
			PrintWarnings("no magazine added or removed.");
		else
			PrintWarnings("magazines updated. Review the containers, then press 'Apply'.");
	}

	//! The magazine the weapon is loaded with.
	protected ResourceName FindMagazineFor(ResourceName weapon)
	{
		return GDC_LoadoutAnalysis.ReadDefaultMagazine(weapon);
	}

	//! Writes the panel changes into the loaded prefab file.
	[ButtonAttribute("Apply")]
	protected void Apply()
	{
		if (!PreparePanel())
			return;

		string absolutePath;
		string reason;
		if (!FindWritableFile(m_Prefab, absolutePath, reason))
		{
			ShowError(string.Format("%1 cannot be modified: %2.\n\nPrefabs of compiled (packed) mods and of the base game are read-only.", m_Prefab.GetPath(), reason));
			return;
		}

		if (!CheckMissingPrefabs("applying changes"))
			return;

		if (!ConfirmPlan())
			return;

		// the dialog stays open while m_Progress holds it
		m_Progress = new WBProgressDialog("GDC Loadout Editor", Workbench.GetModule(WorldEditor));
		SetProgressStep("Preparing the prefab", 0);

		m_bPrefabModified = false;
		bool applied = ApplyTo(m_Prefab, m_LoadedSnapshot, m_aWorn, m_aWeapons, m_aGadgets, m_aContainers, m_aWarnings);
		if (applied)
		{
			SetProgressStep("Reloading the loadout", 1);
			LoadPrefab(m_Prefab);
		}

		m_Progress = null;

		if (!applied)
		{
			ShowError(string.Format("The changes could not be applied to %1. See the console log for details.", m_Prefab.GetPath()));
			return;
		}

		// the tool only changes the prefab in memory: the file is written by the Workbench save
		if (m_bPrefabModified)
			OfferSave(GDC_LoadoutUtils.ShortName(m_Prefab));
	}

	//------------------------------------------------------------------------------------------------
	// Catalog
	//------------------------------------------------------------------------------------------------

	//! Lists the prefabs of the loaded addons fitting the slots of the character, for the view chosen.
	//! The addons are scanned once per Workbench session (a few seconds to a minute with large mods).
	[ButtonAttribute("Search Catalog")]
	protected void SearchCatalog()
	{
		if (!PreparePanel())
			return;

		string folders = m_sCatalogFolders;
		if (folders.Trim().IsEmpty())
			folders = GDC_LoadoutCatalog.DEFAULT_FOLDERS;

		GDC_LoadoutCatalog catalog = GDC_LoadoutCatalog.GetBuilt();
		bool scan = m_bCatalogRescan || !catalog || catalog.GetFolders() != folders;
		if (scan)
		{
			m_Progress = new WBProgressDialog("GDC Loadout Editor", Workbench.GetModule(WorldEditor));
			m_Progress.SetMainTitle("Scanning the addons for the catalog");
			m_Progress.SetActionTitle("Searching prefabs");
			catalog = GDC_LoadoutCatalog.Get(folders, true, m_Progress);
			m_Progress = null;
			m_bCatalogRescan = false;
			Print(string.Format("[GDC LoadoutEditor] catalog: %1 prefabs scanned in %2, %3 can be carried by a character.", catalog.m_iScanned, folders, catalog.m_aEntries.Count()));
		}

		array<ref GDC_LoadoutCatalogMatch> matches = {};
		int total;
		catalog.Match(m_eCatalogView, m_Prefab, m_aWorn, m_aWeapons, m_aGadgets, m_sCatalogFilter, CATALOG_LIMIT, matches, total);

		if (!m_aCatalog)
			m_aCatalog = {};

		m_aCatalog.Clear();
		m_aCatalogViews.Clear();
		m_aCatalogTargets.Clear();
		m_aCatalogLabels.Clear();
		m_aCatalogDetails.Clear();
		m_aCatalogPrefabs.Clear();
		foreach (GDC_LoadoutCatalogMatch match : matches)
		{
			m_aCatalog.Insert(GDC_LoadoutCatalogPick.Create(match.m_sSlotLabel, match.m_Prefab, match.m_sDetails));
			m_aCatalogViews.Insert(match.m_eView);
			m_aCatalogTargets.Insert(match.m_sTarget);
			m_aCatalogLabels.Insert(match.m_sSlotLabel);
			m_aCatalogDetails.Insert(match.m_sDetails);
			m_aCatalogPrefabs.Insert(match.m_Prefab);
		}

		UpdatePropertyPanel();

		string view = typename.EnumToString(GDC_ELoadoutCatalogView, m_eCatalogView);
		if (total == 0)
			Print(string.Format("[GDC LoadoutEditor] catalog %1: nothing fits this character with the filter '%2'.", view, m_sCatalogFilter), LogLevel.WARNING);
		else if (total > matches.Count())
			Print(string.Format("[GDC LoadoutEditor] catalog %1: %2 prefabs fit, the first %3 are listed. Add words to 'Catalog Filter' to narrow the list.", view, total, matches.Count()), LogLevel.WARNING);
		else
			Print(string.Format("[GDC LoadoutEditor] catalog %1: %2 prefabs fit. Tick 'Use' on the ones wanted, then press 'Use Picked'.", view, total));
	}

	//! Puts the ticked catalog results on the loadout: worn gear, weapons and equipment replace the one of their slot,
	//! magazines and items are added to the inventory like 'Distribute Items'. Items carried by replaced gear move to the new gear.
	[ButtonAttribute("Use Picked")]
	protected void UsePicked()
	{
		if (!PreparePanel())
			return;

		if (!RestoreCatalog())
		{
			Print("[GDC LoadoutEditor] the catalog results no longer match the last search (entries added, removed or changed). Press 'Search Catalog' again.", LogLevel.ERROR);
			return;
		}

		array<ref GDC_LoadoutItem> toPlace = {};
		array<string> report = {};
		bool wornChanged;
		int used;
		foreach (int index, GDC_LoadoutCatalogPick pick : m_aCatalog)
		{
			if (!pick.m_bUse || pick.m_Prefab.IsEmpty())
				continue;

			pick.m_bUse = false;
			used++;
			string target = m_aCatalogTargets[index];
			string prefabName = GDC_LoadoutUtils.ShortName(pick.m_Prefab);
			switch (m_aCatalogViews[index])
			{
				case GDC_ELoadoutCatalogView.WORN:
				{
					GDC_LoadoutWornSlot wornSlot = FindWornSlot(target);
					if (!wornSlot)
					{
						report.Insert(string.Format("%1: worn slot '%2' not found, press 'Search Catalog' again.", prefabName, target));
						break;
					}

					if (wornSlot.m_Prefab != pick.m_Prefab)
					{
						wornSlot.m_Prefab = pick.m_Prefab;
						wornChanged = true;
					}

					report.Insert(string.Format("%1 worn in %2.", prefabName, target));
					break;
				}

				case GDC_ELoadoutCatalogView.WEAPONS:
				{
					GDC_LoadoutWeaponSlot weaponSlot = FindWeaponSlot(target);
					if (!weaponSlot)
					{
						report.Insert(string.Format("%1: weapon slot not found, press 'Search Catalog' again.", prefabName));
						break;
					}

					// the magazines of the previous weapon stay in the inventory: say so when the new one does not take them
					ResourceName previous = weaponSlot.m_Prefab;
					int previousMagazines = GDC_LoadoutAnalysis.CountSpareMagazines(weaponSlot, m_aContainers, new map<string, string>());
					weaponSlot.m_Prefab = pick.m_Prefab;
					report.Insert(string.Format("%1 in %2.", prefabName, GDC_LoadoutAnalysis.BaseLabel(weaponSlot.m_sLabel)));
					int keptMagazines = GDC_LoadoutAnalysis.CountSpareMagazines(weaponSlot, m_aContainers, new map<string, string>());
					// -1 when the new weapon takes no magazine: none of them fits
					int notFitting = previousMagazines;
					if (keptMagazines > 0)
						notFitting -= keptMagazines;

					if (previousMagazines > 0 && notFitting > 0)
						report.Insert(string.Format("%1 spare magazines of %2 stay in the inventory and do not fit %3: remove them if they are no longer needed.", notFitting, GDC_LoadoutUtils.ShortName(previous), prefabName));
					break;
				}

				case GDC_ELoadoutCatalogView.EQUIPMENT:
				{
					GDC_LoadoutGadgetSlot gadgetSlot = FindGadgetSlot(target);
					if (!gadgetSlot)
					{
						report.Insert(string.Format("%1: equipment slot '%2' not found, press 'Search Catalog' again.", prefabName, target));
						break;
					}

					gadgetSlot.m_Prefab = pick.m_Prefab;
					report.Insert(string.Format("%1 in %2.", prefabName, target));
					break;
				}

				default:
				{
					int count = Math.Max(pick.m_iCount, 1);
					toPlace.Insert(GDC_LoadoutItem.Create(pick.m_Prefab, count));
					report.Insert(string.Format("%1 x %2 added to the inventory.", count, prefabName));
					break;
				}
			}
		}

		if (used == 0)
		{
			Print("[GDC LoadoutEditor] tick 'Use' on the catalog results to put on the loadout first.", LogLevel.WARNING);
			return;
		}

		if (wornChanged)
		{
			// as 'Refresh Containers', then the items of the replaced gear are placed in the new one
			GDC_LoadoutStorageTree.CollectNodes(m_aWorn, m_aNodes);
			if (!HasMissingWorn())
			{
				GDC_LoadoutStorageTree.Remap(m_aContainers, m_aNodes, toPlace, report);
			}
			else
			{
				GDC_LoadoutStorageTree.Remap(m_aContainers, m_aNodes, null, report);
				report.Insert("some worn gear of this loadout cannot be loaded (missing addon or broken reference), so the items of the replaced gear were not moved.");
			}
		}

		if (!toPlace.IsEmpty())
			GDC_LoadoutStorageTree.Distribute(toPlace, m_aContainers, m_aNodes, m_sDistributionOrder, new GDC_LoadoutItemCache(), report);

		UpdateLabels();
		StoreBindings();
		UpdatePropertyPanel();

		foreach (string line : report)
		{
			Print("[GDC LoadoutEditor] " + line);
		}

		PrintWarnings("catalog picks used. Review the loadout, then press 'Apply'.");
	}

	//! Restores the hidden fields of the catalog results; false when entries were added, removed or changed since the
	//! search. Results are matched by position, so each one must still hold the prefab found at that position: a result
	//! removed then another added would otherwise apply to the wrong slot.
	protected bool RestoreCatalog()
	{
		if (!m_aCatalog || m_aCatalog.Count() != m_aCatalogTargets.Count() || m_aCatalog.Count() != m_aCatalogPrefabs.Count())
			return false;

		foreach (int index, GDC_LoadoutCatalogPick pick : m_aCatalog)
		{
			if (!pick || pick.m_Prefab != m_aCatalogPrefabs[index])
				return false;

			pick.m_sLabel = m_aCatalogLabels[index];
			pick.m_sDetails = m_aCatalogDetails[index];
		}

		return true;
	}

	protected GDC_LoadoutWornSlot FindWornSlot(string slotName)
	{
		foreach (GDC_LoadoutWornSlot slot : m_aWorn)
		{
			if (slot && slot.m_sSlotName == slotName)
				return slot;
		}

		return null;
	}

	protected GDC_LoadoutWeaponSlot FindWeaponSlot(string key)
	{
		foreach (GDC_LoadoutWeaponSlot slot : m_aWeapons)
		{
			if (slot && slot.m_sKey == key)
				return slot;
		}

		return null;
	}

	protected GDC_LoadoutGadgetSlot FindGadgetSlot(string slotName)
	{
		foreach (GDC_LoadoutGadgetSlot slot : m_aGadgets)
		{
			if (slot && slot.m_sSlotName == slotName)
				return slot;
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	// Copy
	//------------------------------------------------------------------------------------------------

	//! Writes the loadout of the panel, for the parts ticked in Copy, into each target prefab. The panel is copied as
	//! shown: press 'Apply' too for the loaded prefab itself. One undo step (Ctrl+Z) for all targets.
	[ButtonAttribute("Copy To Targets")]
	protected void CopyToTargets()
	{
		if (!PreparePanel())
			return;

		GDC_LoadoutCopyOptions options = new GDC_LoadoutCopyOptions();
		options.m_bWorn = m_bCopyWorn;
		options.m_bWeapons = m_bCopyWeapons;
		options.m_bEquipment = m_bCopyEquipment;
		options.m_bInventory = m_bCopyInventory;
		options.m_sDistributionOrder = m_sDistributionOrder;
		if (options.IsEmpty())
		{
			Print("[GDC LoadoutEditor] tick at least one part to copy in the Copy category.", LogLevel.WARNING);
			return;
		}

		if (!CheckMissingPrefabs("copying this loadout"))
			return;

		if (!m_API || m_API.IsPrefabEditMode())
		{
			ShowError("Copy To Targets writes other prefabs: open a world (not a prefab in Edit Prefab mode) first.");
			return;
		}

		array<ResourceName> targets = {};
		array<string> refused = {};
		if (m_aCopyTargets)
		{
			foreach (ResourceName candidate : m_aCopyTargets)
			{
				if (candidate.IsEmpty() || targets.Contains(candidate))
					continue;

				if (GDC_LoadoutUtils.SamePath(candidate, m_Prefab))
				{
					refused.Insert(string.Format("%1: it is the loaded prefab, press 'Apply' for it.", GDC_LoadoutUtils.ShortName(candidate)));
					continue;
				}

				string absolutePath;
				string reason;
				if (!FindWritableFile(candidate, absolutePath, reason))
				{
					refused.Insert(string.Format("%1: read-only, %2.", GDC_LoadoutUtils.ShortName(candidate), reason));
					continue;
				}

				targets.Insert(candidate);
			}
		}

		foreach (string refusal : refused)
		{
			Print("[GDC LoadoutEditor] not copied to " + refusal, LogLevel.WARNING);
		}

		if (targets.IsEmpty())
		{
			Print("[GDC LoadoutEditor] add editable character prefabs to 'Copy Targets' first.", LogLevel.WARNING);
			return;
		}

		string names;
		foreach (ResourceName listed : targets)
		{
			names += "- " + GDC_LoadoutUtils.ShortName(listed) + "\n";
		}

		string question = string.Format("Copy the %1 of %2 (as shown in the panel) to %3 prefabs?\n\n%4\nTheir current %1 are replaced. Prefabs inheriting from a target (child prefabs) change with it, unless they set their own loadout.\n\nOne Ctrl+Z undoes the whole copy until the world is saved.", options.Describe(), GDC_LoadoutUtils.ShortName(m_Prefab), targets.Count(), names);
		if (Workbench.ScriptDialog("GDC Loadout Editor - copy", GDC_LoadoutUtils.DialogText(GDC_LoadoutUtils.DIALOG_QUESTION, question), new GDC_LoadoutCopyDialog()) == 0)
			return;

		m_Progress = new WBProgressDialog("GDC Loadout Editor", Workbench.GetModule(WorldEditor));
		m_bPrefabModified = false;

		bool manageAction = !m_API.IsDoingEditAction();
		if (manageAction)
			m_API.BeginEntityAction("GDC Loadout Editor - copy");

		array<string> copied = {};
		array<string> unchanged = {};
		array<string> failed = {};
		foreach (int index, ResourceName target : targets)
		{
			string targetName = GDC_LoadoutUtils.ShortName(target);
			float progress = index;
			SetProgressStep(string.Format("Copying to %1", targetName), progress / targets.Count());

			GDC_LoadoutAnalysis analysis = GDC_LoadoutAnalysis.ReadPrefab(target);
			if (!analysis)
			{
				failed.Insert(string.Format("%1: not a character prefab.", targetName));
				continue;
			}

			array<string> report = {};
			GDC_LoadoutCopy.Merge(m_aWorn, m_aWeapons, m_aGadgets, m_aContainers, analysis, options, report);

			// checked after the merge: the copied gear may replace the gear of the target that cannot be loaded
			array<ResourceName> targetMissingWorn = {};
			GDC_LoadoutAnalysis.CollectMissingWorn(analysis.m_aMissing, analysis.m_aWorn, targetMissingWorn);
			if (!targetMissingWorn.IsEmpty())
			{
				failed.Insert(string.Format("%1: %2 worn prefabs of its loadout cannot be loaded (missing addon or broken reference, e.g. %3).", targetName, targetMissingWorn.Count(), GDC_LoadoutUtils.ShortName(targetMissingWorn[0])));
				continue;
			}

			foreach (string line : report)
			{
				Print(string.Format("[GDC LoadoutEditor] %1: %2", targetName, line), LogLevel.WARNING);
			}

			// m_bPrefabModified is set by WriteChanges only when it writes: a target that already has the loadout is not modified
			bool modifiedBefore = m_bPrefabModified;
			m_bPrefabModified = false;
			if (!ApplyTo(target, analysis.m_Snapshot, analysis.m_aWorn, analysis.m_aWeapons, analysis.m_aGadgets, analysis.m_aContainers, analysis.m_aWarnings))
				failed.Insert(string.Format("%1: see the errors above.", targetName));
			else if (m_bPrefabModified)
				copied.Insert(targetName);
			else
				unchanged.Insert(targetName);

			m_bPrefabModified = m_bPrefabModified || modifiedBefore;
		}

		if (manageAction)
			m_API.EndEntityAction();

		m_Progress = null;

		foreach (string failure : failed)
		{
			Print("[GDC LoadoutEditor] not copied to " + failure, LogLevel.ERROR);
		}

		Print(string.Format("[GDC LoadoutEditor] loadout copied to %1 of %2 prefabs.", copied.Count(), targets.Count()));
		if (!unchanged.IsEmpty())
			Print(string.Format("[GDC LoadoutEditor] already had this loadout, not modified: %1.", SCR_StringHelper.Join(", ", unchanged)));
		if (!failed.IsEmpty())
			ShowError(string.Format("%1 prefabs could not be written. See the console log for details.", failed.Count()));

		if (m_bPrefabModified)
			OfferSave(SCR_StringHelper.Join(", ", copied));
	}

	//! \param written names of the modified prefabs, for the message
	protected void OfferSave(string written)
	{
		string message = string.Format("The loadout was applied to %1, but the files are not saved yet.\n\n'Save world' saves the world and the modified prefabs (like Ctrl+S, other unsaved changes of the world are saved too).", written);
		if (Workbench.ScriptDialog("GDC Loadout Editor - save", GDC_LoadoutUtils.DialogText(GDC_LoadoutUtils.DIALOG_QUESTION, message), new GDC_LoadoutSaveDialog()) == 0)
		{
			Print(string.Format("[GDC LoadoutEditor] %1 modified but NOT saved. Save the world (Ctrl+S) to write the files.", written), LogLevel.WARNING);
			return;
		}

		WorldEditor worldEditor = Workbench.GetModule(WorldEditor);
		if (worldEditor && worldEditor.Save())
			Print(string.Format("[GDC LoadoutEditor] world saved, %1 written.", written));
		else
			ShowError(string.Format("Saving failed. Save the world with Ctrl+S to write %1.", written));
	}

	protected void SetProgressStep(string action, float progress)
	{
		if (!m_Progress)
			return;

		m_Progress.SetMainTitle("Applying the loadout");
		m_Progress.SetActionTitle(action);
		m_Progress.SetProgress(progress);
	}

	protected void ShowError(string message)
	{
		Print("[GDC LoadoutEditor] " + message, LogLevel.ERROR);
		Workbench.Dialog("GDC Loadout Editor - error", GDC_LoadoutUtils.DialogText(GDC_LoadoutUtils.DIALOG_WARNING, message), string.Empty);
	}

	//------------------------------------------------------------------------------------------------
	// Loading
	//------------------------------------------------------------------------------------------------

	protected bool LoadPrefab(ResourceName prefab)
	{
		if (prefab.IsEmpty())
		{
			Print("[GDC LoadoutEditor] pick a character prefab first.", LogLevel.WARNING);
			return false;
		}

		// remembered before any failure so that automatic loading does not retry it on every event
		m_FailedPrefab = prefab;

		Resource resource = Resource.Load(prefab);
		if (!resource || !resource.IsValid())
		{
			Print(string.Format("[GDC LoadoutEditor] cannot load %1", prefab), LogLevel.ERROR);
			return false;
		}

		IEntitySource source = SCR_BaseContainerTools.FindEntitySource(resource);
		if (!source)
		{
			Print(string.Format("[GDC LoadoutEditor] %1 is not an entity prefab", prefab), LogLevel.ERROR);
			return false;
		}

		// same reading and checks as Check Mission (GDC_LoadoutAnalysis)
		GDC_LoadoutAnalysis analysis = new GDC_LoadoutAnalysis();
		if (!analysis.Read(source, prefab))
			return false;

		GDC_LoadoutSnapshot snapshot = analysis.m_Snapshot;
		m_FailedPrefab = ResourceName.Empty;
		m_LoadedSnapshot = snapshot;
		m_Prefab = prefab;
		m_aWorn = analysis.m_aWorn;
		m_aWeapons = analysis.m_aWeapons;
		m_aGadgets = analysis.m_aGadgets;
		m_aNodes = analysis.m_aNodes;
		m_aContainers = analysis.m_aContainers;
		m_fMaxWeight = analysis.m_fMaxWeight;

		if (!m_aItemsToDistribute)
			m_aItemsToDistribute = {};

		UpdateLabels();
		StoreBindings();
		UpdatePropertyPanel();

		string absolutePath;
		string reason;
		string mode;
		if (FindWritableFile(prefab, absolutePath, reason))
			mode = string.Format("'Apply' modifies %1", absolutePath);
		else
			mode = string.Format("READ-ONLY, it cannot be modified (%1)", reason);

		Print(string.Format("[GDC LoadoutEditor] loaded %1 - %2", prefab.GetPath(), mode));
		int disabled = snapshot.CountDisabledEntries();
		if (disabled == 1)
			Print("[GDC LoadoutEditor] 1 inventory entry is disabled (Enabled 0): the game spawns nothing from it, so it is not shown and never modified.");
		else if (disabled > 1)
			Print(string.Format("[GDC LoadoutEditor] %1 inventory entries are disabled (Enabled 0): the game spawns nothing from them, so they are not shown and never modified.", disabled));

		ReportMissingPrefabs(snapshot);
		PrintWarnings(string.Empty);
		return true;
	}

	//! Lists once the prefabs of the loadout that cannot be loaded: their addon (e.g. RHS) is not loaded in this
	//! Workbench session, or the reference is broken (file removed or renamed in a mod). Only missing worn gear blocks
	//! 'Apply': its storages cannot be read.
	protected void ReportMissingPrefabs(notnull GDC_LoadoutSnapshot snapshot)
	{
		GDC_LoadoutAnalysis.CollectMissingPrefabs(snapshot, m_aMissingPrefabs);
		if (m_aMissingPrefabs.IsEmpty())
			return;

		string message = string.Format("%1 prefabs used by this loadout cannot be loaded: %2. Either their addon (e.g. RHS) is not loaded in this Workbench session, or the reference is broken (file removed or renamed in a mod).", m_aMissingPrefabs.Count(), JoinShortNames(m_aMissingPrefabs));
		if (HasMissingWorn())
			message += " The storages of the missing worn gear cannot be read, so their items are shown as NOT ON CURRENT GEAR, and 'Apply' is refused while that gear is worn: load the missing addon, or replace the gear in the panel.";
		else
			message += " None of them is worn gear: 'Apply' writes them back as they are. Replace them in the panel if their reference is broken.";

		Print("[GDC LoadoutEditor] " + message, LogLevel.WARNING);
	}

	//! True when worn gear of the panel cannot be loaded (see CheckMissingPrefabs).
	protected bool HasMissingWorn()
	{
		if (!m_aWorn || m_aMissingPrefabs.IsEmpty())
			return false;

		array<ResourceName> missingWorn = {};
		GDC_LoadoutAnalysis.CollectMissingWorn(m_aMissingPrefabs, m_aWorn, missingWorn);
		return !missingWorn.IsEmpty();
	}

	//! Refuses to write while worn gear of the panel cannot be loaded: its storages cannot be read, so the inventory would
	//! be written inconsistently. Other prefabs of the panel that cannot be loaded (weapon, equipment, inventory item)
	//! are written back as they are, with a warning: a missing item no longer used in the panel is not checked.
	//! \param action what is refused, e.g. "applying changes"
	//! \return true when the panel can be written
	protected bool CheckMissingPrefabs(string action)
	{
		if (m_aMissingPrefabs.IsEmpty() || !m_aWorn || !m_aWeapons || !m_aGadgets || !m_aContainers)
			return true;

		array<ResourceName> missingWorn = {};
		GDC_LoadoutAnalysis.CollectMissingWorn(m_aMissingPrefabs, m_aWorn, missingWorn);
		if (!missingWorn.IsEmpty())
		{
			ShowError(string.Format("%1 worn prefabs cannot be loaded (e.g. %2): either their addon (such as RHS) is not loaded in this Workbench session, or the reference is broken (file removed or renamed in a mod). Their storages cannot be read.\n\nLoad the missing addon then press 'Load', or replace this gear in the panel, before %3.", missingWorn.Count(), GDC_LoadoutUtils.ShortName(missingWorn[0]), action));
			return false;
		}

		array<ResourceName> inUse = {};
		GDC_LoadoutAnalysis.CollectMissingInUse(m_aMissingPrefabs, m_aWorn, m_aWeapons, m_aGadgets, m_aContainers, inUse);
		if (!inUse.IsEmpty())
			Print(string.Format("[GDC LoadoutEditor] %1 prefabs of the panel cannot be loaded and are written back as they are: %2. Replace them in the panel if their reference is broken.", inUse.Count(), JoinShortNames(inUse)), LogLevel.WARNING);

		return true;
	}

	//! "A, B, C, ..." : short names of the first prefabs of the list
	protected static string JoinShortNames(notnull array<ResourceName> prefabs, int limit = 8)
	{
		string names;
		foreach (int index, ResourceName prefab : prefabs)
		{
			if (index == limit)
			{
				names += ", ...";
				break;
			}

			if (index > 0)
				names += ", ";

			names += GDC_LoadoutUtils.ShortName(prefab);
		}

		return names;
	}

	//! True when the panel shows the prefab of the Character field. A newly picked prefab is loaded instead,
	//! and the caller stops so the user sees the loaded loadout before acting on it.
	protected bool IsLoaded()
	{
		if (m_Prefab.IsEmpty())
		{
			Print("[GDC LoadoutEditor] pick a character prefab in 'Character', then press 'Load'.", LogLevel.WARNING);
			return false;
		}

		if (m_LoadedSnapshot && m_LoadedSnapshot.m_Prefab == m_Prefab)
			return true;

		if (LoadPrefab(m_Prefab))
			Print("[GDC LoadoutEditor] the newly picked character was loaded. Review it, then press the button again.", LogLevel.WARNING);

		return false;
	}

	//------------------------------------------------------------------------------------------------
	// Containers
	//------------------------------------------------------------------------------------------------

	protected void RebuildContainers()
	{
		if (!m_aContainers)
			m_aContainers = {};

		GDC_LoadoutStorageTree.CollectNodes(m_aWorn, m_aNodes);
		GDC_LoadoutStorageTree.Remap(m_aContainers, m_aNodes);
		UpdateLabels();
	}

	protected void UpdateLabels()
	{
		if (!m_aWeapons)
			m_aWeapons = {};

		GDC_LoadoutAnalysis.Check(m_aContainers, m_aNodes, m_aWeapons, m_aWarnings, null);
		UpdateSummary();
	}

	protected void UpdateSummary()
	{
		if (!m_aSummary)
			m_aSummary = {};

		m_aSummary.Clear();
		if (!m_aWorn || !m_aWeapons || !m_aGadgets || !m_aContainers)
			return;

		array<string> lines = {};
		GDC_LoadoutSummary.Build(m_aWorn, m_aWeapons, m_aGadgets, m_aContainers, m_aNodes, m_fMaxWeight, lines);
		foreach (string line : lines)
		{
			m_aSummary.Insert(GDC_LoadoutSummaryLine.Create(line));
		}
	}

	protected void PrintWarnings(string doneMessage)
	{
		if (!doneMessage.IsEmpty())
			Print("[GDC LoadoutEditor] " + doneMessage);

		foreach (string warning : m_aWarnings)
		{
			Print("[GDC LoadoutEditor] " + warning, LogLevel.WARNING);
		}
	}


	//------------------------------------------------------------------------------------------------
	// Write checks
	//------------------------------------------------------------------------------------------------

	//! A prefab can be modified in place when a loaded, non-vanilla addon holds it as a loose file on disk.
	//! When several addons hold the same path, the last loaded one wins, as for resource loading.
	protected bool FindWritableFile(ResourceName prefab, out string absolutePath, out string reason)
	{
		absolutePath = string.Empty;
		array<string> addonIDs = SCR_AddonTool.GetAllAddonIDs();
		foreach (string addonID : addonIDs)
		{
			if (SCR_AddonTool.IsVanillaAddon(addonID))
				continue;

			string candidate;
			if (Workbench.GetAbsolutePath(SCR_AddonTool.ToFileSystem(addonID) + prefab.GetPath(), candidate, true) && FileIO.FileExists(candidate))
				absolutePath = candidate;
		}

		if (absolutePath.IsEmpty())
		{
			reason = "no editable addon holds this file (base game or packed addon)";
			return false;
		}

		return true;
	}

	//! Asks for confirmation before a write that looks like corrupted panel data: large inventory loss,
	//! several clothing slots emptied, or several slots receiving the same item.
	protected bool ConfirmPlan()
	{
		GDC_LoadoutPlan plan = new GDC_LoadoutPlan();
		array<string> errors = {};
		if (!GDC_LoadoutPrefabIO.Plan(m_LoadedSnapshot, m_aWorn, m_aWeapons, m_aGadgets, m_aContainers, REMOVE_EMPTY_ENTRIES, plan, errors))
			return true; // errors are reported by the real write, which stops before writing anything

		string reasons;
		if (plan.m_iItemsBefore > 0 && plan.m_iItemsAfter * 2 < plan.m_iItemsBefore)
			reasons += string.Format("- only %1 of the %2 inventory items are kept\n", plan.m_iItemsAfter, plan.m_iItemsBefore);

		if (plan.m_iWornCleared >= 2)
			reasons += string.Format("- %1 clothing slots are emptied\n", plan.m_iWornCleared);

		int sameValueWrites = plan.GetMaxSameValueWrites();
		if (sameValueWrites >= 2)
			reasons += string.Format("- %1 slots receive the same item\n", sameValueWrites);

		if (reasons.IsEmpty())
			return true;

		string message = "This write looks unusual:\n" + reasons + "\nChanges:\n";
		foreach (string change : plan.m_aChanges)
		{
			message += change + "\n";
		}

		message += "\nWrite anyway?";
		if (Workbench.ScriptDialog("GDC Loadout Editor - confirm", GDC_LoadoutUtils.DialogText(GDC_LoadoutUtils.DIALOG_WARNING, message), new GDC_LoadoutConfirmDialog()) != 0)
			return true;

		Print("[GDC LoadoutEditor] cancelled, nothing was written.", LogLevel.WARNING);
		return false;
	}

	//------------------------------------------------------------------------------------------------
	// Panel state
	//------------------------------------------------------------------------------------------------

	//! Restores the hidden state of the panel entries and rebinds the containers to the current clothing.
	//! Refuses when the panel no longer matches what was loaded, instead of writing wrong data.
	protected bool PreparePanel()
	{
		if (!IsLoaded() || !RestoreBindings())
			return false;

		RebuildContainers();
		StoreBindings();
		UpdatePropertyPanel();
		return true;
	}

	//! Called after the tool itself filled the panel, so every entry is set.
	protected void StoreBindings()
	{
		m_bPanelChangeShown = false;
		m_aWornKeys.Clear();
		foreach (GDC_LoadoutWornSlot worn : m_aWorn)
		{
			if (worn)
				m_aWornKeys.Insert(worn.m_sSlotName);
		}

		m_aWeaponKeys.Clear();
		m_aWeaponLabels.Clear();
		m_aWeaponSlotTypes.Clear();
		foreach (GDC_LoadoutWeaponSlot weapon : m_aWeapons)
		{
			if (!weapon)
				continue;

			m_aWeaponKeys.Insert(weapon.m_sKey);
			m_aWeaponLabels.Insert(weapon.m_sLabel);
			m_aWeaponSlotTypes.Insert(weapon.m_sSlotType);
		}

		m_aGadgetKeys.Clear();
		foreach (GDC_LoadoutGadgetSlot gadget : m_aGadgets)
		{
			if (gadget)
				m_aGadgetKeys.Insert(gadget.m_sSlotName);
		}

		m_aContainerBindings.Clear();
		foreach (GDC_LoadoutContainer container : m_aContainers)
		{
			if (!container)
				continue;

			GDC_LoadoutContainer binding = new GDC_LoadoutContainer();
			CopyBinding(container, binding);
			m_aContainerBindings.Insert(binding);
		}
	}

	protected bool RestoreBindings(bool quiet = false)
	{
		if (!m_aWorn || !m_aWeapons || !m_aGadgets || !m_aContainers
			|| m_aWorn.Count() != m_aWornKeys.Count()
			|| m_aWeapons.Count() != m_aWeaponKeys.Count()
			|| m_aGadgets.Count() != m_aGadgetKeys.Count()
			|| m_aContainers.Count() != m_aContainerBindings.Count())
		{
			if (!quiet)
				RefusePanelChange("lines added or removed in " + ChangedSections());

			return false;
		}

		foreach (int wornIndex, GDC_LoadoutWornSlot worn : m_aWorn)
		{
			if (!worn)
				return FailRestore(quiet);

			worn.m_sSlotName = m_aWornKeys[wornIndex];
		}

		foreach (int weaponIndex, GDC_LoadoutWeaponSlot weapon : m_aWeapons)
		{
			if (!weapon)
				return FailRestore(quiet);

			weapon.m_sKey = m_aWeaponKeys[weaponIndex];
			weapon.m_sLabel = m_aWeaponLabels[weaponIndex];
			weapon.m_sSlotType = m_aWeaponSlotTypes[weaponIndex];
		}

		foreach (int gadgetIndex, GDC_LoadoutGadgetSlot gadget : m_aGadgets)
		{
			if (!gadget)
				return FailRestore(quiet);

			gadget.m_sSlotName = m_aGadgetKeys[gadgetIndex];
		}

		foreach (int containerIndex, GDC_LoadoutContainer container : m_aContainers)
		{
			if (!container)
				return FailRestore(quiet);

			CopyBinding(m_aContainerBindings[containerIndex], container);
			if (!container.m_aItems)
				container.m_aItems = {};
		}

		return true;
	}

	protected bool FailRestore(bool quiet)
	{
		if (!quiet)
			RefusePanelChange("empty lines in the panel");

		return false;
	}

	//! Sections of the panel whose number of lines changed since the tool last filled it, e.g. "Worn, Inventory".
	protected string ChangedSections()
	{
		array<string> sections = {};
		if (!m_aWorn || m_aWorn.Count() != m_aWornKeys.Count())
			sections.Insert("Worn");

		if (!m_aWeapons || m_aWeapons.Count() != m_aWeaponKeys.Count())
			sections.Insert("Weapons");

		if (!m_aGadgets || m_aGadgets.Count() != m_aGadgetKeys.Count())
			sections.Insert("Equipment");

		if (!m_aContainers || m_aContainers.Count() != m_aContainerBindings.Count())
			sections.Insert("Inventory");

		string text;
		foreach (int index, string section : sections)
		{
			if (index > 0)
				text += ", ";

			text += section;
		}

		return text;
	}

	//! Every button but Load refuses while lines were added or removed in the panel: each line stands for a slot or a
	//! storage of the prefab, by position. The panel shows nothing of it, so the first refusal is explained in a dialog;
	//! the next ones only write to the console.
	protected void RefusePanelChange(string reason)
	{
		Print(string.Format("[GDC LoadoutEditor] the panel no longer matches the loaded prefab (%1). Press 'Load'. Nothing was written.", reason), LogLevel.ERROR);
		if (m_bPanelChangeShown)
			return;

		m_bPanelChangeShown = true;
		string message = string.Format("The panel no longer matches the loaded prefab (%1). Nothing was written.", reason)
			+ "\n\nLines of Worn, Weapons, Equipment and Inventory cannot be added (+) or removed: each one stands for a slot or a storage of the prefab."
			+ "\n- To add or change clothing, a backpack, a weapon or equipment, pick its prefab in the existing line (BACK for a backpack, empty when the character has none)."
			+ "\n- To remove it, empty the prefab of its line."
			+ "\n- After a change in Worn, press 'Refresh Containers': it adds or removes the Inventory containers."
			+ "\n- To add items, use the Items of a container, or 'Items To Distribute'."
			+ "\n\nPress 'Load' to restore the panel. The changes not applied yet are lost.";
		Workbench.Dialog("GDC Loadout Editor - panel changed", GDC_LoadoutUtils.DialogText(GDC_LoadoutUtils.DIALOG_WARNING, message), string.Empty);
	}

	//! Copies the hidden fields (not the items) of a container.
	protected static void CopyBinding(notnull GDC_LoadoutContainer source, notnull GDC_LoadoutContainer target)
	{
		target.m_sLabel = source.m_sLabel;
		target.m_sTargetStorage = source.m_sTargetStorage;
		target.m_iTargetPurpose = source.m_iTargetPurpose;
		target.m_sNodePath = source.m_sNodePath;
		if (source.m_Fill)
			target.m_Fill = GDC_LoadoutFillBar.Create(source.m_Fill.m_sText);

		array<int> sourceIndices = {};
		if (source.m_aSourceIndices)
			sourceIndices.Copy(source.m_aSourceIndices);

		target.m_aSourceIndices = sourceIndices;
	}

	//------------------------------------------------------------------------------------------------
	// Writing
	//------------------------------------------------------------------------------------------------

	//! Writes a loadout (the panel, or a copy of it merged into another prefab's loadout) into the target prefab.
	//! \param snapshot the target prefab as read before the loadout was edited: the write stops if the prefab changed since
	//! \param warnings remarks on the loadout, printed after the write
	protected bool ApplyTo(
		ResourceName target,
		notnull GDC_LoadoutSnapshot snapshot,
		notnull array<ref GDC_LoadoutWornSlot> worn,
		notnull array<ref GDC_LoadoutWeaponSlot> weapons,
		notnull array<ref GDC_LoadoutGadgetSlot> gadgets,
		notnull array<ref GDC_LoadoutContainer> containers,
		notnull array<string> warnings)
	{
		if (!m_API)
		{
			Print("[GDC LoadoutEditor] World Editor API unavailable", LogLevel.ERROR);
			return false;
		}

		bool manageAction = !m_API.IsDoingEditAction();
		if (manageAction)
			m_API.BeginEntityAction("GDC Loadout Editor");

		IEntitySource prefab = AcquirePrefabSource(target);
		bool success;
		if (prefab)
			success = WriteChanges(prefab, target, snapshot, worn, weapons, gadgets, containers, warnings);

		m_WriteResource = null;

		if (manageAction)
			m_API.EndEntityAction();

		return success;
	}

	//! Prefab entity source to write into: the opened prefab in Edit Prefab mode, otherwise the ancestor of a temporary entity
	//! (vanilla SCR_PrefabHelper approach). The temporary entity is deleted right away, before any write: while it exists,
	//! the World Editor recreates it (character, gear, weapons) after every change made to the prefab.
	protected IEntitySource AcquirePrefabSource(ResourceName target)
	{
		if (m_API.IsPrefabEditMode())
		{
			IEntitySource opened = SCR_WorldEditorToolHelper.GetPrefabEditModeEntitySource();
			if (opened && opened.GetAncestor() && GDC_LoadoutUtils.SamePath(opened.GetAncestor().GetResourceName(), target))
				return IEntitySource.Cast(opened.GetAncestor());

			Print("[GDC LoadoutEditor] in Edit Prefab mode, only the opened prefab can be written. Open a world to edit another prefab.", LogLevel.ERROR);
			return null;
		}

		// keeps the prefab resource loaded while its source is written
		m_WriteResource = Resource.Load(target);

		IEntitySource tempEntity = m_API.CreateEntity(target, string.Empty, m_API.GetCurrentEntityLayerId(), null, vector.Zero, vector.Zero);
		if (!tempEntity)
		{
			Print(string.Format("[GDC LoadoutEditor] cannot instantiate %1 in the current layer (is it locked?)", target.GetPath()), LogLevel.ERROR);
			return null;
		}

		IEntitySource prefab = IEntitySource.Cast(tempEntity.GetAncestor());
		m_API.DeleteEntity(tempEntity);

		if (!prefab)
			Print(string.Format("[GDC LoadoutEditor] cannot reach the prefab of %1", target.GetPath()), LogLevel.ERROR);

		return prefab;
	}

	protected bool WriteChanges(
		notnull IEntitySource prefab,
		ResourceName target,
		notnull GDC_LoadoutSnapshot snapshot,
		notnull array<ref GDC_LoadoutWornSlot> worn,
		notnull array<ref GDC_LoadoutWeaponSlot> weapons,
		notnull array<ref GDC_LoadoutGadgetSlot> gadgets,
		notnull array<ref GDC_LoadoutContainer> containers,
		notnull array<string> warnings)
	{
		GDC_LoadoutSnapshot current = new GDC_LoadoutSnapshot();
		if (!GDC_LoadoutPrefabIO.Read(prefab, target, current))
			return false;

		string difference = snapshot.Compare(current);
		if (!difference.IsEmpty())
		{
			Print(string.Format("[GDC LoadoutEditor] the prefab changed since it was loaded (%1). Press 'Load' and redo your changes.", difference), LogLevel.ERROR);
			return false;
		}

		GDC_LoadoutPlan plan = new GDC_LoadoutPlan();
		array<string> errors = {};
		if (!GDC_LoadoutPrefabIO.Plan(current, worn, weapons, gadgets, containers, REMOVE_EMPTY_ENTRIES, plan, errors))
		{
			foreach (string planError : errors)
			{
				Print("[GDC LoadoutEditor] " + planError, LogLevel.ERROR);
			}

			Print("[GDC LoadoutEditor] nothing was written.", LogLevel.ERROR);
			return false;
		}

		if (plan.IsEmpty())
		{
			Print(string.Format("[GDC LoadoutEditor] %1 already has this loadout.", target.GetPath()));
			return true;
		}

		if (!GDC_LoadoutPrefabIO.Execute(m_API, prefab, current, plan, m_Progress))
		{
			Print("[GDC LoadoutEditor] applying stopped halfway. Undo (Ctrl+Z) or reload the prefab before retrying.", LogLevel.ERROR);
			return false;
		}

		// the file itself is written by the Workbench save, like any other prefab change
		m_bPrefabModified = true;
		Print(string.Format("[GDC LoadoutEditor] applied to %1. Save with the Workbench to write the file.", target.GetPath()));
		foreach (string change : plan.m_aChanges)
		{
			Print("[GDC LoadoutEditor]   " + change);
		}

		foreach (string warning : warnings)
		{
			Print("[GDC LoadoutEditor] " + warning, LogLevel.WARNING);
		}

		return true;
	}
}
#endif
