#ifdef WORKBENCH
//! Summary of a loadout shown by the Loadout Editor: total weight against the character's limit, weight by part, and for
//! each worn gear with storages its weight, what it carries and how full it is.
class GDC_LoadoutSummary
{
	//! Start of the detail line under each gear line
	protected static const string DETAILS_INDENT = "  └ ";

	//------------------------------------------------------------------------------------------------
	//! \param maxWeight weight limit of the character's inventory, 0 when none
	static void Build(
		notnull array<ref GDC_LoadoutWornSlot> worn,
		notnull array<ref GDC_LoadoutWeaponSlot> weapons,
		notnull array<ref GDC_LoadoutGadgetSlot> gadgets,
		notnull array<ref GDC_LoadoutContainer> containers,
		notnull array<ref GDC_LoadoutStorageNode> nodes,
		float maxWeight,
		notnull array<string> outLines)
	{
		outLines.Clear();
		GDC_LoadoutItemCache cache = new GDC_LoadoutItemCache();

		float wornWeight, weaponsWeight, equipmentWeight, inventoryWeight;
		float total = GDC_LoadoutAnalysis.ComputeWeights(worn, weapons, gadgets, containers, cache, wornWeight, weaponsWeight, equipmentWeight, inventoryWeight);

		string totalLine = "TOTAL" + GDC_LoadoutUtils.SEPARATOR + Kg(total);
		if (maxWeight > 0)
		{
			totalLine = string.Format("TOTAL%1%2 / %3", GDC_LoadoutUtils.SEPARATOR, Num(total), Kg(maxWeight));
			if (total > maxWeight)
				totalLine = GDC_LoadoutUtils.ICON_OVER_LIMIT + " " + totalLine + "  OVERWEIGHT +" + GDC_LoadoutUtils.ExcessKg(total - maxWeight);
		}

		outLines.Insert(totalLine);
		outLines.Insert(string.Format("PARTS%1worn %2, weapons %3, equip. %4, inv. %5", GDC_LoadoutUtils.SEPARATOR,
			Num(wornWeight), Num(weaponsWeight), Num(equipmentWeight), Kg(inventoryWeight)));

		foreach (GDC_LoadoutWornSlot wornSlot : worn)
		{
			if (wornSlot && !wornSlot.m_Prefab.IsEmpty())
				AddGearLine(wornSlot, containers, nodes, cache, outLines);
		}

		int overLimit;
		foreach (GDC_LoadoutContainer container : containers)
		{
			if (container && container.m_sLabel.StartsWith(GDC_LoadoutUtils.ICON_OVER_LIMIT))
				overLimit++;
		}

		if (overLimit == 1)
			outLines.Insert(GDC_LoadoutUtils.ICON_OVER_LIMIT + " 1 container over its limits: see Inventory");
		else if (overLimit > 1)
			outLines.Insert(string.Format("%1 %2 containers over their limits: see Inventory", GDC_LoadoutUtils.ICON_OVER_LIMIT, overLimit));
	}

	//------------------------------------------------------------------------------------------------
	//! Two lines for gear with storages, short enough for a narrow panel:
	//! "VEST  ·  Vest_ALICE" then "  └ 1.2 + 3.4 kg  ·  volume 54 %  ·  slots 3 / 4" (weight of the gear + weight carried)
	protected static void AddGearLine(
		notnull GDC_LoadoutWornSlot wornSlot,
		notnull array<ref GDC_LoadoutContainer> containers,
		notnull array<ref GDC_LoadoutStorageNode> nodes,
		notnull GDC_LoadoutItemCache cache,
		notnull array<string> outLines)
	{
		float carried, usedVolume, capacity;
		int usedSlots, slotCount;
		bool hasStorage, inAlert;
		foreach (GDC_LoadoutContainer container : containers)
		{
			if (!container)
				continue;

			GDC_LoadoutStorageNode node = GDC_LoadoutStorageTree.FindByPath(nodes, container.m_sNodePath, container.m_iTargetPurpose);
			if (!node || !GDC_LoadoutUtils.SamePath(node.m_sRootSlot, wornSlot.m_sSlotName))
				continue;

			// the gear is marked as soon as one of its containers is (titles are refreshed before the summary)
			if (container.m_sLabel.StartsWith(GDC_LoadoutUtils.ICON_OVER_LIMIT))
				inAlert = true;

			if (!node.IsGeneral())
				continue;

			hasStorage = true;
			carried += cache.UsedWeight(container);
			if (node.m_bSlotBased)
			{
				// the items placed in the slots, as in the container title: refused items do not fill a slot
				array<string> itemTypes = {};
				cache.CollectTypes(container, itemTypes);
				array<string> refused = {};
				usedSlots += node.FitSlots(itemTypes, refused);
				slotCount += node.m_aSlotTypes.Count();
			}
			else if (node.m_bCapacityKnown)
			{
				bool hasUnknown;
				usedVolume += cache.UsedVolume(container, hasUnknown);
				capacity += node.m_fCapacity;
			}
		}

		if (!hasStorage)
			return;

		array<string> details = {};
		details.Insert(Num(Math.Max(cache.Get(wornSlot.m_Prefab).m_fWeight, 0)) + " + " + Kg(carried));
		if (capacity > 0)
			details.Insert("volume " + GDC_LoadoutUtils.PercentText(usedVolume / capacity));

		if (slotCount > 0)
			details.Insert(string.Format("slots %1 / %2", usedSlots, slotCount));

		string nameLine = GDC_LoadoutUtils.Upper(wornSlot.m_sSlotName) + GDC_LoadoutUtils.SEPARATOR + GDC_LoadoutUtils.ShortName(wornSlot.m_Prefab);
		if (inAlert || (capacity > 0 && usedVolume > capacity))
			nameLine = GDC_LoadoutUtils.ICON_OVER_LIMIT + " " + nameLine;

		outLines.Insert(nameLine);
		outLines.Insert(DETAILS_INDENT + SCR_StringHelper.Join(GDC_LoadoutUtils.SEPARATOR, details));
	}

	//------------------------------------------------------------------------------------------------
	//! "12.3 kg"
	static string Kg(float weight)
	{
		return Num(weight) + " kg";
	}

	//! "12.3": a weight without its unit, when the unit closes the list
	static string Num(float weight)
	{
		return weight.ToString(-1, 1);
	}
}
#endif
