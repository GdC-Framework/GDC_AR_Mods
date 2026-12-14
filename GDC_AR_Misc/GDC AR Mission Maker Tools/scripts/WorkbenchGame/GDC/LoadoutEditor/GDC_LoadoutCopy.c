#ifdef WORKBENCH
//! Parts of a loadout copied by 'Copy To Targets'
class GDC_LoadoutCopyOptions
{
	bool m_bWorn = true;
	bool m_bWeapons = true;
	bool m_bEquipment = true;
	bool m_bInventory = true;

	//! Gear filled first when items have to be placed again ("Vest,Jacket,..."), as for 'Distribute Items'
	string m_sDistributionOrder = "Vest,ArmoredVest,Jacket,Pants,Back";

	//------------------------------------------------------------------------------------------------
	bool IsEmpty()
	{
		return !m_bWorn && !m_bWeapons && !m_bEquipment && !m_bInventory;
	}

	//------------------------------------------------------------------------------------------------
	//! "worn gear, weapons, inventory"
	string Describe()
	{
		array<string> parts = {};
		if (m_bWorn)
			parts.Insert("worn gear");

		if (m_bWeapons)
			parts.Insert("weapons");

		if (m_bEquipment)
			parts.Insert("equipment");

		if (m_bInventory)
			parts.Insert("inventory");

		return SCR_StringHelper.Join(", ", parts);
	}
}

//! Copies a loadout (the panel of the Loadout Editor) onto the loadout of another character prefab, read by GDC_LoadoutAnalysis.
//! Only the target analysis is changed; the prefab is written afterwards by GDC_LoadoutPrefabIO.Plan and Execute, like 'Apply'.
class GDC_LoadoutCopy
{
	//------------------------------------------------------------------------------------------------
	//! Turns the target loadout into the source one, for the parts chosen:
	//! - worn gear, weapons and equipment: slot by slot, by slot name; a slot the target does not have is reported;
	//! - inventory: the target inventory is emptied, then each source container is copied to the same storage of the
	//!   target. Items whose storage is not on the target gear are placed again ('Distribute Items' rules).
	//! Without the inventory, the target keeps its items: those whose storage disappears with the new gear are placed again.
	static void Merge(
		notnull array<ref GDC_LoadoutWornSlot> worn,
		notnull array<ref GDC_LoadoutWeaponSlot> weapons,
		notnull array<ref GDC_LoadoutGadgetSlot> gadgets,
		notnull array<ref GDC_LoadoutContainer> containers,
		notnull GDC_LoadoutAnalysis target,
		notnull GDC_LoadoutCopyOptions options,
		notnull array<string> outReport)
	{
		if (options.m_bWorn)
		{
			foreach (GDC_LoadoutWornSlot sourceWorn : worn)
			{
				if (!sourceWorn)
					continue;

				GDC_LoadoutWornSlot targetWorn = FindWorn(target.m_aWorn, sourceWorn.m_sSlotName);
				if (targetWorn)
					targetWorn.m_Prefab = sourceWorn.m_Prefab;
				else if (!sourceWorn.m_Prefab.IsEmpty())
					outReport.Insert(string.Format("worn slot '%1' does not exist on this character, %2 not copied.", sourceWorn.m_sSlotName, GDC_LoadoutUtils.ShortName(sourceWorn.m_Prefab)));
			}
		}

		if (options.m_bWeapons)
		{
			foreach (GDC_LoadoutWeaponSlot sourceWeapon : weapons)
			{
				if (!sourceWeapon)
					continue;

				GDC_LoadoutWeaponSlot targetWeapon = FindWeapon(target.m_aWeapons, sourceWeapon.m_sKey);
				if (targetWeapon)
					targetWeapon.m_Prefab = sourceWeapon.m_Prefab;
				else if (!sourceWeapon.m_Prefab.IsEmpty())
					outReport.Insert(string.Format("%1 does not exist on this character, %2 not copied.", GDC_LoadoutAnalysis.BaseLabel(sourceWeapon.m_sLabel), GDC_LoadoutUtils.ShortName(sourceWeapon.m_Prefab)));
			}
		}

		if (options.m_bEquipment)
		{
			foreach (GDC_LoadoutGadgetSlot sourceGadget : gadgets)
			{
				if (!sourceGadget)
					continue;

				GDC_LoadoutGadgetSlot targetGadget = FindGadget(target.m_aGadgets, sourceGadget.m_sSlotName);
				if (targetGadget)
					targetGadget.m_Prefab = sourceGadget.m_Prefab;
				else if (!sourceGadget.m_Prefab.IsEmpty())
					outReport.Insert(string.Format("equipment slot '%1' does not exist on this character, %2 not copied.", sourceGadget.m_sSlotName, GDC_LoadoutUtils.ShortName(sourceGadget.m_Prefab)));
			}
		}

		GDC_LoadoutStorageTree.CollectNodes(target.m_aWorn, target.m_aNodes);

		array<ref GDC_LoadoutItem> toPlace = {};
		if (options.m_bInventory)
		{
			// emptied containers keep their prefab entries, so that Apply empties them
			foreach (GDC_LoadoutContainer emptied : target.m_aContainers)
			{
				if (emptied)
					emptied.m_aItems.Clear();
			}

			GDC_LoadoutStorageTree.Remap(target.m_aContainers, target.m_aNodes);
			foreach (GDC_LoadoutContainer source : containers)
			{
				if (source && source.CountItems() > 0)
					CopyContainer(source, target, toPlace);
			}

			// containers copied as they are (destinations not on the gear) take their place in the list
			GDC_LoadoutStorageTree.Remap(target.m_aContainers, target.m_aNodes);
		}
		else
		{
			GDC_LoadoutStorageTree.Remap(target.m_aContainers, target.m_aNodes, toPlace, outReport);
		}

		if (!toPlace.IsEmpty())
		{
			GDC_LoadoutStorageTree.Distribute(toPlace, target.m_aContainers, target.m_aNodes, options.m_sDistributionOrder, new GDC_LoadoutItemCache(), outReport);
			outReport.Insert(string.Format("%1 items placed again in the gear of this character.", CountItems(toPlace)));
		}

		GDC_LoadoutAnalysis.Check(target.m_aContainers, target.m_aNodes, target.m_aWeapons, target.m_aWarnings, target.m_aOverLimit, target.m_aNotOnGear);
	}

	//------------------------------------------------------------------------------------------------
	//! Copies the items of a source container to the target container of the same storage. A source container whose
	//! storage is not on the source gear is copied as it is; items whose storage is not on the target gear go to toPlace,
	//! even when the target keeps an entry aimed at that storage (left by gear it no longer wears, often inherited): that
	//! entry stays empty.
	protected static void CopyContainer(notnull GDC_LoadoutContainer source, notnull GDC_LoadoutAnalysis target, notnull array<ref GDC_LoadoutItem> toPlace)
	{
		string key = source.GetKey();
		bool sourceOnGear = !source.m_sNodePath.IsEmpty();
		foreach (GDC_LoadoutContainer candidate : target.m_aContainers)
		{
			if (!candidate || candidate.GetKey() != key)
				continue;

			// same path, but not on the target gear: the items are placed again below
			if (sourceOnGear && candidate.m_sNodePath.IsEmpty())
				continue;

			foreach (GDC_LoadoutItem item : source.m_aItems)
			{
				if (item)
					candidate.AddItem(item.m_Prefab, item.m_iCount);
			}

			return;
		}

		if (source.m_sNodePath.IsEmpty())
		{
			GDC_LoadoutContainer copy = new GDC_LoadoutContainer();
			copy.m_sTargetStorage = source.m_sTargetStorage;
			copy.m_iTargetPurpose = source.m_iTargetPurpose;
			foreach (GDC_LoadoutItem copiedItem : source.m_aItems)
			{
				if (copiedItem)
					copy.AddItem(copiedItem.m_Prefab, copiedItem.m_iCount);
			}

			target.m_aContainers.Insert(copy);
			return;
		}

		foreach (GDC_LoadoutItem orphan : source.m_aItems)
		{
			if (!orphan || orphan.m_Prefab.IsEmpty() || orphan.m_iCount <= 0)
				continue;

			bool merged;
			foreach (GDC_LoadoutItem listed : toPlace)
			{
				if (listed.m_Prefab == orphan.m_Prefab)
				{
					listed.m_iCount += orphan.m_iCount;
					merged = true;
					break;
				}
			}

			if (!merged)
				toPlace.Insert(GDC_LoadoutItem.Create(orphan.m_Prefab, orphan.m_iCount));
		}
	}

	//------------------------------------------------------------------------------------------------
	protected static int CountItems(notnull array<ref GDC_LoadoutItem> items)
	{
		int count;
		foreach (GDC_LoadoutItem item : items)
		{
			if (item && item.m_iCount > 0)
				count += item.m_iCount;
		}

		return count;
	}

	//------------------------------------------------------------------------------------------------
	protected static GDC_LoadoutWornSlot FindWorn(notnull array<ref GDC_LoadoutWornSlot> slots, string slotName)
	{
		foreach (GDC_LoadoutWornSlot slot : slots)
		{
			if (slot && slot.m_sSlotName == slotName)
				return slot;
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	protected static GDC_LoadoutWeaponSlot FindWeapon(notnull array<ref GDC_LoadoutWeaponSlot> slots, string key)
	{
		foreach (GDC_LoadoutWeaponSlot slot : slots)
		{
			if (slot && slot.m_sKey == key)
				return slot;
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	protected static GDC_LoadoutGadgetSlot FindGadget(notnull array<ref GDC_LoadoutGadgetSlot> slots, string slotName)
	{
		foreach (GDC_LoadoutGadgetSlot slot : slots)
		{
			if (slot && slot.m_sSlotName == slotName)
				return slot;
		}

		return null;
	}
}
#endif
