#ifdef WORKBENCH
//! Unit tests of Check Mission and of the loadout analysis it shares with the Loadout Editor, run from the command line
//! by Tools/MissionCheckTests/run_tests.py (-wbModule=ResourceManager -plugin=GDC_MMCheckUnitTestsPlugin -run).
//! Each test writes "[GDC_CHECK_TEST] PASS|FAIL <name> <detail>", the last line "[GDC_CHECK_TEST] END <failures>".
[WorkbenchPluginAttribute(name: "GDC Check Mission Unit Tests", wbModules: { "ResourceManager" })]
class GDC_MMCheckUnitTestsPlugin : WorkbenchPlugin
{
	protected static const string PREFIX = "[GDC_CHECK_TEST]";
	protected static const string CHARACTERS = "Prefabs/GDC_CheckTests/Characters/";
	protected static const ResourceName RIFLEMAN = "{26A9756790131354}Prefabs/Characters/Factions/BLUFOR/US_Army/Character_US_Rifleman.et";
	protected static const ResourceName UNARMED = "{2F912ED6E399FF47}Prefabs/Characters/Factions/BLUFOR/US_Army/Character_US_Unarmed.et";
	protected static const ResourceName MAGAZINE = "{D8F2CA92583B23D3}Prefabs/Weapons/Magazines/Magazine_556x45_STANAG_30rnd_M855_M856_Last_5Tracer.et";
	protected static const ResourceName CANTEEN = "{630FB4AD4A735264}Prefabs/Items/Equipment/Canteens/Canteen_US_01.et";

	protected int m_iFailures;

	//------------------------------------------------------------------------------------------------
	override void RunCommandline()
	{
		TestCatalogue();
		TestTexts();
		TestResourceStates();
		TestExcludedAddons();
		TestLoadouts();
		TestLoadoutEditor();
		TestMissingAndMovedStorage();
		TestHoldsNothing();
		Print(string.Format("%1 END %2", PREFIX, m_iFailures), LogLevel.NORMAL);
		Workbench.Exit(0);
	}

	//------------------------------------------------------------------------------------------------
	protected void Check(string name, bool ok, string detail = string.Empty)
	{
		string result = "PASS";
		LogLevel level = LogLevel.NORMAL;
		if (!ok)
		{
			result = "FAIL";
			level = LogLevel.ERROR;
			m_iFailures++;
		}

		Print(string.Format("%1 %2 %3 %4", PREFIX, result, name, detail), level);
	}

	//------------------------------------------------------------------------------------------------
	//! Every rule complete in both languages, same placeholders, unique ids and titles, MODSET rules verified and sourced.
	protected void TestCatalogue()
	{
		array<GDC_EMMCheckLanguage> languages = { GDC_EMMCheckLanguage.ENGLISH, GDC_EMMCheckLanguage.FRENCH };
		set<string> ids = new set<string>();
		foreach (GDC_MMCheckRule rule : GDC_MMCheckCatalog.GetRules())
		{
			string id = rule.m_sId;
			Check("catalogue.unique_id " + id, !ids.Contains(id));
			ids.Insert(id);
			Check("catalogue.block " + id, rule.m_iBlock >= 1 && rule.m_iBlock <= GDC_MMCheckCatalog.GetBlockTitles().Count());

			array<string> problems = {};
			array<string> fixes = {};
			foreach (GDC_EMMCheckLanguage language : languages)
			{
				GDC_MMCheckText.s_eLanguage = language;
				string languageName = typename.EnumToString(GDC_EMMCheckLanguage, language);
				Check("catalogue.title " + id + " " + languageName, !rule.GetTitle().IsEmpty());
				Check("catalogue.problem " + id + " " + languageName, !rule.GetProblem().IsEmpty());
				Check("catalogue.description " + id + " " + languageName, !rule.GetDescription().IsEmpty());
				// a feature may exist in several frameworks (triggers, teleport): the title names the framework
				if (rule.m_sOrigin == GDC_MMCheckOrigin.TILW)
					Check("catalogue.title_names_framework " + id + " " + languageName, rule.GetTitle().Contains("TILW"), rule.GetTitle());
				problems.Insert(rule.GetProblem());
				fixes.Insert(rule.GetFix());
			}

			GDC_MMCheckText.s_eLanguage = GDC_EMMCheckLanguage.ENGLISH;
			Check("catalogue.placeholders " + id, Placeholders(problems[0]) == Placeholders(problems[1]) && Placeholders(fixes[0]) == Placeholders(fixes[1]),
				Placeholders(problems[0]) + " / " + Placeholders(problems[1]));
			Check("catalogue.fix_both_or_none " + id, fixes[0].IsEmpty() == fixes[1].IsEmpty());

			if (rule.m_eFamily == GDC_EMMCheckFamily.MODSET)
			{
				Check("catalogue.modset_verified " + id, !rule.m_sVerifiedAddon.IsEmpty() && !rule.m_sVerifiedVersion.IsEmpty() && !rule.m_sVerifiedOn.IsEmpty());
				Check("catalogue.modset_sheet " + id, !rule.m_sKB.IsEmpty());
			}
		}

		foreach (GDC_EMMCheckLanguage language : languages)
		{
			GDC_MMCheckText.s_eLanguage = language;
			set<string> titles = new set<string>();
			foreach (GDC_MMCheckRule titled : GDC_MMCheckCatalog.GetRules())
			{
				Check("catalogue.unique_title " + titled.m_sId, !titles.Contains(titled.GetTitle()), titled.GetTitle());
				titles.Insert(titled.GetTitle());
			}
		}

		GDC_MMCheckText.s_eLanguage = GDC_EMMCheckLanguage.ENGLISH;
		// the list may be empty; each entry has a 16-character GUID, a name and a reason
		foreach (GDC_MMCheckExcludedAddon excluded : GDC_MMCheckCatalog.GetExcludedAddons())
		{
			Check("catalogue.excluded_addon " + excluded.m_sName, excluded.m_sGUID.Length() == 16 && !excluded.m_sName.IsEmpty() && !excluded.GetReason().IsEmpty());
		}
		Check("catalogue.sheet_url", GDC_MMCheckCatalog.GetSheetUrl("x").StartsWith("https://github.com/") && GDC_MMCheckCatalog.GetSheetUrl("").IsEmpty());
	}

	//------------------------------------------------------------------------------------------------
	//! \return "%1%2" for a text holding %2 and %1: the placeholders it uses, in order
	protected static string Placeholders(string text)
	{
		string found;
		for (int n = 1; n <= 9; n++)
		{
			if (text.Contains("%" + n.ToString()))
				found += "%" + n.ToString();
		}

		return found;
	}

	//------------------------------------------------------------------------------------------------
	protected void TestTexts()
	{
		Check("text.char_count", GDC_MMCheckLog.CharCount("Où") == 2 && GDC_MMCheckLog.CharCount("Problème") == 8);
		Check("text.pad", GDC_MMCheckLog.Pad("Où", 5) == "Où   ");
		Check("text.upper", GDC_MMCheckLog.Upper("réglages des systèmes") == "RÉGLAGES DES SYSTÈMES", GDC_MMCheckLog.Upper("réglages des systèmes"));

		GDC_MMCheckText.s_eLanguage = GDC_EMMCheckLanguage.FRENCH;
		Check("text.counts_fr", GDC_MMCheckText.Errors(0) == "aucune erreur" && GDC_MMCheckText.Warnings(1) == "1 avertissement" && GDC_MMCheckText.Infos(2) == "2 infos");
		Check("text.pick_fr", GDC_MMCheckText.T("a", "b") == "b" && GDC_MMCheckText.T("a", "") == "a");
		GDC_MMCheckText.s_eLanguage = GDC_EMMCheckLanguage.ENGLISH;
		Check("text.counts_en", GDC_MMCheckText.Errors(0) == "no error" && GDC_MMCheckText.Warnings(1) == "1 warning" && GDC_MMCheckText.Infos(2) == "2 info");
	}

	//------------------------------------------------------------------------------------------------
	//! Rule 2.1: how a reference is resolved, the cases the engine handles in a surprising way.
	protected void TestResourceStates()
	{
		CheckState("resource.ok", "{E0A05C76552E7F58}Prefabs/AI/SCR_AIWorld.et", GDC_MMCheckContext.RESOURCE_OK);
		CheckState("resource.renamed_path", "{E0A05C76552E7F58}Prefabs/AI/Renamed_AIWorld.et", GDC_MMCheckContext.RESOURCE_OK);
		CheckState("resource.path_only", "Prefabs/AI/SCR_AIWorld.et", GDC_MMCheckContext.RESOURCE_OK);
		CheckState("resource.missing", "{6C0A11E0C4EC59F2}Prefabs/GDC_CheckTests/MissingPrefab.et", GDC_MMCheckContext.RESOURCE_MISSING);
		CheckState("resource.missing_path_only", "Prefabs/GDC_CheckTests/MissingPrefab.et", GDC_MMCheckContext.RESOURCE_MISSING);
		// unknown GUID on an existing path: repaired from the path by the Workbench when it opens the world
		CheckState("resource.wrong_guid", "{6C0A11E0C4EC59F4}Prefabs/AI/SCR_AIWorld.et", GDC_MMCheckContext.RESOURCE_OK);
	}

	//------------------------------------------------------------------------------------------------
	//! Rule 2.4 with made-up lists, of loaded addons and of excluded addons: loading a missing addon opens a modal dialog,
	//! and the catalog's list may be empty. The made-up addon is excluded only from Reforger Lobby missions (PS_GameModeCoop).
	protected void TestExcludedAddons()
	{
		array<ref GDC_MMCheckExcludedAddon> excludedAddons = {};
		excludedAddons.Insert(new GDC_MMCheckExcludedAddon("0123456789ABCDEF", "Made-up Addon", "PS_GameModeCoop",
			"made-up reason.", "raison inventée."));
		array<string> withAddon = { "58D0FB3206B6F859", "0123456789ABCDEF" };
		array<string> withoutAddon = { "58D0FB3206B6F859" };
		set<string> lobbyMission = new set<string>();
		lobbyMission.Insert("PS_GameModeCoop");
		lobbyMission.Insert("SCR_AIWorld");
		set<string> otherMission = new set<string>();
		otherMission.Insert("SCR_AIWorld");

		array<GDC_MMCheckExcludedAddon> found = GDC_MMCheckBlockResources.FindExcludedAddons(withAddon, lobbyMission, excludedAddons);
		Check("excluded.with_lobby", found.Count() == 1 && found[0].m_sGUID == "0123456789ABCDEF", found.Count().ToString());
		Check("excluded.without_lobby", GDC_MMCheckBlockResources.FindExcludedAddons(withAddon, otherMission, excludedAddons).IsEmpty());
		Check("excluded.not_loaded", GDC_MMCheckBlockResources.FindExcludedAddons(withoutAddon, lobbyMission, excludedAddons).IsEmpty());
		Check("excluded.reason_both_languages", found.Count() == 1 && !found[0].GetReason().IsEmpty());
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckState(string name, ResourceName resource, int expected)
	{
		int state = GDC_MMCheckContext.ResolveResourceState(resource);
		Check(name, state == expected, string.Format("state %1, expected %2", state, expected));
	}

	//------------------------------------------------------------------------------------------------
	//! GDC_LoadoutAnalysis, shared by the Loadout Editor and rules 3.6 to 3.10.
	protected void TestLoadouts()
	{
		GDC_LoadoutAnalysis rifleman = GDC_LoadoutAnalysis.ReadPrefab(RIFLEMAN);
		Check("loadout.read", rifleman != null);
		if (rifleman)
		{
			Check("loadout.primary", rifleman.GetPrimaryWeapon().GetPath() == "Prefabs/Weapons/Rifles/M16/Rifle_M16A2.et", rifleman.GetPrimaryWeapon());
			Check("loadout.spare_magazines", rifleman.GetPrimarySpareMagazines() == 6, rifleman.GetPrimarySpareMagazines().ToString());
			Check("loadout.clean", rifleman.m_aOverLimit.IsEmpty() && rifleman.m_aNotOnGear.IsEmpty() && rifleman.m_aMissing.IsEmpty());
			float weight = rifleman.GetTotalWeight();
			Check("loadout.weight", weight > 15 && weight < 40 && rifleman.m_fMaxWeight == 80, string.Format("%1 / %2", weight, rifleman.m_fMaxWeight));
			Check("loadout.weapon_label", WeaponLabel(rifleman).EndsWith("6 spare magazines"), WeaponLabel(rifleman));
		}

		GDC_LoadoutAnalysis unarmed = GDC_LoadoutAnalysis.ReadPrefab(UNARMED);
		Check("loadout.overflow", unarmed && unarmed.m_aOverLimit.Count() == 2, LoadoutDetail(unarmed));
		Check("loadout.no_primary", unarmed && unarmed.GetPrimarySpareMagazines() == -1);

		GDC_LoadoutAnalysis noSpare = ReadTest("T_NoSpare");
		Check("loadout.no_spare", noSpare && noSpare.GetPrimarySpareMagazines() == 0, LoadoutDetail(noSpare));
		Check("loadout.no_spare_label", noSpare && WeaponLabel(noSpare).Contains(GDC_LoadoutAnalysis.NO_SPARE_MAGAZINE), WeaponLabel(noSpare));

		GDC_LoadoutAnalysis missing = ReadTest("T_Missing");
		Check("loadout.missing_prefab", missing && missing.m_aMissing.Count() == 1, LoadoutDetail(missing));

		GDC_LoadoutAnalysis heavy = ReadTest("T_Heavy");
		Check("loadout.heavy", heavy && heavy.GetTotalWeight() > heavy.m_fMaxWeight, LoadoutDetail(heavy));

		GDC_LoadoutAnalysis notOnGear = ReadTest("T_NotOnGear");
		Check("loadout.not_on_gear", notOnGear && notOnGear.m_aNotOnGear.Count() == 1 && notOnGear.m_aOverLimit.IsEmpty(), LoadoutDetail(notOnGear));

		Check("loadout.not_a_character", GDC_LoadoutAnalysis.ReadPrefab("{E0A05C76552E7F58}Prefabs/AI/SCR_AIWorld.et") == null);

		TestDisabledEntries(rifleman);
	}

	//------------------------------------------------------------------------------------------------
	//! Disabled inventory entries (Enabled 0): read, but neither shown, counted nor written.
	protected void TestDisabledEntries(GDC_LoadoutAnalysis rifleman)
	{
		GDC_LoadoutAnalysis disabled = ReadTest("T_Disabled");
		if (!disabled || !rifleman)
		{
			Check("loadout.disabled_read", false, "T_Disabled or the Rifleman not read");
			return;
		}

		array<int> disabledIndices = {};
		foreach (GDC_LoadoutEntryRef entryRef : disabled.m_Snapshot.m_aEntries)
		{
			if (!entryRef.m_bEnabled)
				disabledIndices.Insert(entryRef.m_iIndex);
		}

		Check("loadout.disabled_read", disabledIndices.Count() == 2 && disabled.m_Snapshot.CountDisabledEntries() == 2, disabledIndices.Count().ToString());

		bool sourceOfContainer;
		foreach (GDC_LoadoutContainer container : disabled.m_aContainers)
		{
			foreach (int sourceIndex : container.m_aSourceIndices)
			{
				if (disabledIndices.Contains(sourceIndex))
					sourceOfContainer = true;
			}
		}

		Check("loadout.disabled_not_shown", !sourceOfContainer);
		Check("loadout.disabled_not_counted", CountItems(disabled) == CountItems(rifleman) && disabled.GetPrimarySpareMagazines() == 6 && disabled.m_aOverLimit.IsEmpty(),
			string.Format("items %1 / %2, %3", CountItems(disabled), CountItems(rifleman), LoadoutDetail(disabled)));

		// applying the loadout as read must write nothing, and above all never remove or fill a disabled entry
		GDC_LoadoutPlan plan = new GDC_LoadoutPlan();
		array<string> errors = {};
		bool planned = GDC_LoadoutPrefabIO.Plan(disabled.m_Snapshot, disabled.m_aWorn, disabled.m_aWeapons, disabled.m_aGadgets, disabled.m_aContainers, true, plan, errors);
		Check("editor.disabled_untouched", planned && plan.IsEmpty(), SCR_StringHelper.Join(" | ", plan.m_aChanges) + SCR_StringHelper.Join(" | ", errors));
	}

	//------------------------------------------------------------------------------------------------
	//! Loadout Editor: magazines, catalog, summary and copy.
	protected void TestLoadoutEditor()
	{
		GDC_LoadoutAnalysis rifleman = GDC_LoadoutAnalysis.ReadPrefab(RIFLEMAN);
		Check("editor.read", rifleman != null);
		if (!rifleman)
			return;

		ResourceName rifle = rifleman.GetPrimaryWeapon();
		ResourceName magazine = GDC_LoadoutAnalysis.ReadDefaultMagazine(rifle);
		Check("editor.default_magazine", magazine == MAGAZINE, magazine);
		Check("editor.magazine_fits", GDC_LoadoutAnalysis.MagazineFits(MAGAZINE, rifle) && !GDC_LoadoutAnalysis.MagazineFits(CANTEEN, rifle));

		ResourceName vest;
		foreach (GDC_LoadoutWornSlot worn : rifleman.m_aWorn)
		{
			if (worn.m_sSlotName == "Vest")
				vest = worn.m_Prefab;
		}

		GDC_LoadoutItemCache cache = new GDC_LoadoutItemCache();
		CheckKind("editor.classify_rifle", rifle, GDC_ELoadoutCatalogKind.WEAPON, "primary", cache);
		CheckKind("editor.classify_magazine", MAGAZINE, GDC_ELoadoutCatalogKind.MAGAZINE, GDC_LoadoutAnalysis.ReadMagazineWell(MAGAZINE), cache);
		CheckKind("editor.classify_vest", vest, GDC_ELoadoutCatalogKind.WORN, string.Empty, cache);
		CheckKind("editor.classify_canteen", CANTEEN, GDC_ELoadoutCatalogKind.ITEM, string.Empty, cache);
		Check("editor.classify_character", GDC_LoadoutCatalog.Classify(RIFLEMAN, cache) == null);

		GDC_LoadoutCatalog catalog = new GDC_LoadoutCatalog();
		catalog.Build("Prefabs/Weapons/Rifles/M16,Prefabs/Weapons/Magazines");
		array<GDC_LoadoutCatalogEntry> rifles = {};
		catalog.Find(GDC_ELoadoutCatalogKind.WEAPON, "primary", GDC_LoadoutCatalog.SplitWords("M16A2"), rifles);
		Check("editor.catalog_find", HasEntry(rifles, rifle), string.Format("%1 scanned, %2 kept, %3 found", catalog.m_iScanned, catalog.m_aEntries.Count(), rifles.Count()));

		array<ref GDC_LoadoutCatalogMatch> matches = {};
		int total;
		catalog.Match(GDC_ELoadoutCatalogView.MAGAZINES, RIFLEMAN, rifleman.m_aWorn, rifleman.m_aWeapons, rifleman.m_aGadgets, string.Empty, 500, matches, total);
		bool defaultListed;
		bool allFit = true;
		foreach (GDC_LoadoutCatalogMatch match : matches)
		{
			if (match.m_Prefab == MAGAZINE)
				defaultListed = match.m_sDetails.Contains("loaded in the weapon");

			if (!GDC_LoadoutAnalysis.MagazineFits(match.m_Prefab, rifle))
				allFit = false;
		}

		Check("editor.catalog_magazines", total > 0 && defaultListed && allFit, string.Format("%1 magazines", total));

		catalog.Match(GDC_ELoadoutCatalogView.WEAPONS, RIFLEMAN, rifleman.m_aWorn, rifleman.m_aWeapons, rifleman.m_aGadgets, "m16a2", 500, matches, total);
		bool riflePrimary;
		foreach (GDC_LoadoutCatalogMatch weaponMatch : matches)
		{
			if (weaponMatch.m_Prefab == rifle && weaponMatch.m_sTarget.EndsWith(":0"))
				riflePrimary = weaponMatch.m_sDetails.Contains("current");
		}

		Check("editor.catalog_weapons", riflePrimary, string.Format("%1 weapons", total));

		// WeaponSlotType read from the prefab, not from the displayed label
		string primaryType;
		foreach (GDC_LoadoutWeaponSlot weaponSlot : rifleman.m_aWeapons)
		{
			if (weaponSlot && GDC_LoadoutAnalysis.IsPrimarySlot(weaponSlot))
				primaryType = GDC_LoadoutAnalysis.GetSlotType(weaponSlot);
		}

		Check("editor.slot_type", primaryType == "primary", primaryType);

		// 'Manage Magazines': spare magazines in the inventory now, shown in the dialog
		array<GDC_LoadoutWeaponSlot> armed = {};
		array<int> spares = {};
		map<string, string> wells = new map<string, string>();
		foreach (GDC_LoadoutWeaponSlot armedSlot : rifleman.m_aWeapons)
		{
			if (!armedSlot || armedSlot.m_Prefab.IsEmpty() || GDC_LoadoutAnalysis.IsGrenadeSlot(armedSlot))
				continue;

			armed.Insert(armedSlot);
			spares.Insert(GDC_LoadoutAnalysis.CountSpareMagazines(armedSlot, rifleman.m_aContainers, wells));
		}

		array<string> carried = {};
		GDC_LoadoutMagazinesDialog.CarriedLines(armed, spares, carried);
		string carriedText = SCR_StringHelper.Join(" | ", carried);
		bool carriedOk = carried.Count() >= 3 && carried[0] == "Primary: " + GDC_LoadoutUtils.ShortName(rifle) + GDC_LoadoutUtils.SEPARATOR + "6 spare magazines"
			&& carriedText.Contains("Handgun: ") && carriedText.Contains("Others: ");
		Check("editor.magazines_carried", carriedOk, carriedText);
		GDC_LoadoutMagazinesDialog magazinesDialog = new GDC_LoadoutMagazinesDialog();
		magazinesDialog.SetCarried(armed, spares);
		Check("editor.magazines_prefilled", magazinesDialog.m_iPrimary == 6 && magazinesDialog.GetWanted(GDC_LoadoutMagazinesDialog.PRIMARY) == 6,
			string.Format("%1 / %2 / %3", magazinesDialog.m_iPrimary, magazinesDialog.m_iHandgun, magazinesDialog.m_iOthers));
		// a dialog closed as it opened (number typed but not committed) changes nothing; one changed field does
		GDC_LoadoutMagazinesDialog openedDialog = new GDC_LoadoutMagazinesDialog();
		openedDialog.SetCarried(armed, spares);
		bool unchangedSeen = !magazinesDialog.HasChanged(openedDialog);
		magazinesDialog.m_iPrimary = 4;
		bool loweredSeen = magazinesDialog.HasChanged(openedDialog);
		Check("editor.magazines_changed", unchangedSeen && loweredSeen, string.Format("unchanged %1, lowered %2", unchangedSeen, loweredSeen));
		// lowering a count: the extra magazines leave the containers, an emptied entry with them
		GDC_LoadoutAnalysis lowered = GDC_LoadoutAnalysis.ReadPrefab(RIFLEMAN);
		GDC_LoadoutWeaponSlot loweredRifle;
		foreach (GDC_LoadoutWeaponSlot loweredSlot : lowered.m_aWeapons)
		{
			if (loweredSlot && GDC_LoadoutAnalysis.IsPrimarySlot(loweredSlot))
				loweredRifle = loweredSlot;
		}

		int takenTwo = GDC_LoadoutAnalysis.TakeSpareMagazines(loweredRifle, lowered.m_aContainers, 2, wells);
		int leftFour = GDC_LoadoutAnalysis.CountSpareMagazines(loweredRifle, lowered.m_aContainers, wells);
		int takenAll = GDC_LoadoutAnalysis.TakeSpareMagazines(loweredRifle, lowered.m_aContainers, 10, wells);
		int leftNone = GDC_LoadoutAnalysis.CountSpareMagazines(loweredRifle, lowered.m_aContainers, wells);
		bool emptyEntry = false;
		foreach (GDC_LoadoutContainer loweredContainer : lowered.m_aContainers)
		{
			if (!loweredContainer || !loweredContainer.m_aItems)
				continue;

			foreach (GDC_LoadoutItem loweredItem : loweredContainer.m_aItems)
			{
				if (loweredItem && loweredItem.m_iCount <= 0)
					emptyEntry = true;
			}
		}

		Check("editor.magazines_removed", takenTwo == 2 && leftFour == 4 && takenAll == 4 && leftNone == 0 && !emptyEntry && CountItems(lowered) == CountItems(rifleman) - 6,
			string.Format("taken %1 then %2, left %3 then %4, items %5 / %6", takenTwo, takenAll, leftFour, leftNone, CountItems(lowered), CountItems(rifleman)));
		Check("editor.spare_text", GDC_LoadoutAnalysis.SpareMagazinesText(-1) == "takes no magazine" && GDC_LoadoutAnalysis.SpareMagazinesText(0) == "no spare magazine"
			&& GDC_LoadoutAnalysis.SpareMagazinesText(1) == "1 spare magazine" && GDC_LoadoutAnalysis.SpareMagazinesText(4) == "4 spare magazines");

		array<string> lines = {};
		GDC_LoadoutSummary.Build(rifleman.m_aWorn, rifleman.m_aWeapons, rifleman.m_aGadgets, rifleman.m_aContainers, rifleman.m_aNodes, rifleman.m_fMaxWeight, lines);
		string summary = SCR_StringHelper.Join(" | ", lines);
		Check("editor.summary", lines.Count() >= 4 && lines[0].StartsWith("TOTAL") && lines[0].Contains("80.0 kg") && summary.Contains("VEST" + GDC_LoadoutUtils.SEPARATOR) && summary.Contains("└ "), summary);

		string halfBar = GDC_LoadoutUtils.FillBar(0.5);
		string almostFull = GDC_LoadoutUtils.FillBar(0.99);
		Check("editor.fill_bar", halfBar.StartsWith("██████████░") && !almostFull.EndsWith("█") && GDC_LoadoutUtils.FillBar(1.5) == GDC_LoadoutUtils.FillBar(1) && GDC_LoadoutUtils.PercentText(0.54) == "54 %", halfBar);
		Check("editor.excess_rounded_up", GDC_LoadoutUtils.ExcessKg(0.04) == "0.1 kg" && GDC_LoadoutUtils.ExcessKg(1.2) == "1.2 kg", GDC_LoadoutUtils.ExcessKg(0.04));

		GDC_LoadoutCopyOptions options = new GDC_LoadoutCopyOptions();
		array<string> report = {};
		GDC_LoadoutAnalysis same = GDC_LoadoutAnalysis.ReadPrefab(RIFLEMAN);
		GDC_LoadoutCopy.Merge(rifleman.m_aWorn, rifleman.m_aWeapons, rifleman.m_aGadgets, rifleman.m_aContainers, same, options, report);
		GDC_LoadoutPlan samePlan = PlanOf(same);
		Check("editor.copy_same", samePlan && samePlan.IsEmpty(), PlanDetail(samePlan, report));

		report.Clear();
		GDC_LoadoutAnalysis unarmed = GDC_LoadoutAnalysis.ReadPrefab(UNARMED);
		GDC_LoadoutCopy.Merge(rifleman.m_aWorn, rifleman.m_aWeapons, rifleman.m_aGadgets, rifleman.m_aContainers, unarmed, options, report);
		GDC_LoadoutPlan unarmedPlan = PlanOf(unarmed);
		bool copied = unarmedPlan && !unarmedPlan.IsEmpty() && unarmed.GetPrimaryWeapon() == rifle
			&& unarmed.GetPrimarySpareMagazines() == 6 && CountItems(unarmed) == CountItems(rifleman);
		Check("editor.copy_other", copied, string.Format("items %1 / %2, %3", CountItems(unarmed), CountItems(rifleman), PlanDetail(unarmedPlan, report)));

		// the target keeps entries aimed at the pouches of a vest it no longer wears (inherited): the items copied from
		// those pouches are placed again, not put back in them
		report.Clear();
		GDC_LoadoutAnalysis noVest = ReadTest("T_NoVest");
		if (!noVest)
		{
			Check("editor.copy_not_on_gear", false, "T_NoVest not read");
			return;
		}

		GDC_LoadoutCopyOptions keepWorn = new GDC_LoadoutCopyOptions();
		keepWorn.m_bWorn = false;
		GDC_LoadoutCopy.Merge(rifleman.m_aWorn, rifleman.m_aWeapons, rifleman.m_aGadgets, rifleman.m_aContainers, noVest, keepWorn, report);
		int leftInPouches;
		int pouchEntries;
		foreach (GDC_LoadoutContainer noVestContainer : noVest.m_aContainers)
		{
			if (!noVestContainer || !noVestContainer.m_sNodePath.IsEmpty())
				continue;

			string pouchTarget = noVestContainer.m_sTargetStorage;
			pouchTarget.ToLower();
			if (!pouchTarget.StartsWith("vest/vest_alice_rifleman.et/"))
				continue;

			pouchEntries++;
			leftInPouches += noVestContainer.CountItems();
		}

		Check("editor.copy_not_on_gear", pouchEntries > 0 && leftInPouches == 0 && CountItems(noVest) == CountItems(rifleman),
			string.Format("%1 pouch entries off the gear holding %2 items, items %3 / %4, report: %5", pouchEntries, leftInPouches, CountItems(noVest), CountItems(rifleman), SCR_StringHelper.Join(" | ", report)));
	}

	//------------------------------------------------------------------------------------------------
	//! Loadout Editor: prefabs that cannot be loaded (only worn gear blocks Apply) and TargetStorage paths of a file moved
	//! in its mod (rebound by 'Refresh Containers').
	protected void TestMissingAndMovedStorage()
	{
		// a missing inventory item is not worn gear, and no longer counts once removed from the panel
		GDC_LoadoutAnalysis missing = ReadTest("T_Missing");
		Check("editor.missing_read", missing && missing.m_aMissing.Count() == 1, LoadoutDetail(missing));
		if (missing && missing.m_aMissing.Count() == 1)
		{
			array<ResourceName> missingWorn = {};
			GDC_LoadoutAnalysis.CollectMissingWorn(missing.m_aMissing, missing.m_aWorn, missingWorn);
			array<ResourceName> inUse = {};
			GDC_LoadoutAnalysis.CollectMissingInUse(missing.m_aMissing, missing.m_aWorn, missing.m_aWeapons, missing.m_aGadgets, missing.m_aContainers, inUse);
			Check("editor.missing_item_not_worn", missingWorn.IsEmpty() && inUse.Count() == 1, string.Format("worn %1, in use %2", missingWorn.Count(), inUse.Count()));

			foreach (GDC_LoadoutContainer container : missing.m_aContainers)
			{
				if (!container)
					continue;

				for (int index = container.m_aItems.Count() - 1; index >= 0; index--)
				{
					if (container.m_aItems[index] && missing.m_aMissing.Contains(container.m_aItems[index].m_Prefab))
						container.m_aItems.Remove(index);
				}
			}

			GDC_LoadoutAnalysis.CollectMissingInUse(missing.m_aMissing, missing.m_aWorn, missing.m_aWeapons, missing.m_aGadgets, missing.m_aContainers, inUse);
			Check("editor.missing_item_replaced", inUse.IsEmpty(), string.Format("in use %1", inUse.Count()));
		}

		GDC_LoadoutAnalysis rifleman = GDC_LoadoutAnalysis.ReadPrefab(RIFLEMAN);
		if (!rifleman)
		{
			Check("editor.moved_read", false);
			return;
		}

		// worn gear that cannot be loaded blocks Apply
		ResourceName vest;
		foreach (GDC_LoadoutWornSlot worn : rifleman.m_aWorn)
		{
			if (worn && worn.m_sSlotName == "Vest")
				vest = worn.m_Prefab;
		}

		array<ResourceName> wornMissing = { vest };
		array<ResourceName> blocking = {};
		GDC_LoadoutAnalysis.CollectMissingWorn(wornMissing, rifleman.m_aWorn, blocking);
		Check("editor.missing_worn", !vest.IsEmpty() && blocking.Count() == 1 && blocking[0] == vest, vest);

		// a prefab path of worn gear in another folder finds that gear; a slot path or an unknown file does not
		GDC_LoadoutStorageNode wornNode;
		foreach (GDC_LoadoutStorageNode node : rifleman.m_aNodes)
		{
			if (node && node.IsGeneral() && node.m_sParentPath.IsEmpty())
			{
				wornNode = node;
				break;
			}
		}

		if (!wornNode)
		{
			Check("editor.moved_prefab", false, "no worn storage on the rifleman");
			return;
		}

		string wornFile = FilePath.StripPath(wornNode.m_Prefab.GetPath());
		string oldPath = "Prefabs/Characters/OldFolder/" + wornFile;
		GDC_LoadoutStorageNode moved = GDC_LoadoutStorageTree.FindMovedPrefab(rifleman.m_aNodes, oldPath, 0);
		bool slotPathLeftOut = GDC_LoadoutStorageTree.FindMovedPrefab(rifleman.m_aNodes, wornNode.m_sPath, 0) == null;
		bool unknownLeftOut = GDC_LoadoutStorageTree.FindMovedPrefab(rifleman.m_aNodes, "Prefabs/Characters/OldFolder/Unknown_GDCTest.et", 0) == null;
		string movedPath = "none";
		if (moved)
			movedPath = moved.m_sPath;

		Check("editor.moved_prefab", moved == wornNode && slotPathLeftOut && unknownLeftOut, string.Format("%1 -> %2 (expected %3)", oldPath, movedPath, wornNode.m_sPath));

		// 'Refresh Containers' puts the items of the old path back in that gear, and Apply writes its slot path
		GDC_LoadoutContainer orphan = new GDC_LoadoutContainer();
		orphan.m_sTargetStorage = oldPath;
		orphan.AddItem(CANTEEN, 1);
		rifleman.m_aContainers.Insert(orphan);
		array<ref GDC_LoadoutItem> toDistribute = {};
		array<string> report = {};
		GDC_LoadoutStorageTree.Remap(rifleman.m_aContainers, rifleman.m_aNodes, toDistribute, report);
		bool rebound = orphan.m_sNodePath == wornNode.m_sPath && orphan.m_sTargetStorage == wornNode.m_sPath && toDistribute.IsEmpty();
		Check("editor.moved_rebound", rebound && SCR_StringHelper.Join(" | ", report).Contains("put back in"), string.Format("node '%1', target '%2', %3 to distribute, report: %4",
			orphan.m_sNodePath, orphan.m_sTargetStorage, toDistribute.Count(), SCR_StringHelper.Join(" | ", report)));
	}

	//------------------------------------------------------------------------------------------------
	//! Loadout Editor: gear with a cloth node storage. The ALICE belt holds nothing itself (only its pouches do), the
	//! items aimed at it are flagged and moved; the ALICE backpack keeps its main compartment.
	protected void TestHoldsNothing()
	{
		GDC_LoadoutAnalysis rifleman = GDC_LoadoutAnalysis.ReadPrefab(RIFLEMAN);
		if (!rifleman)
		{
			Check("editor.holds_nothing_read", false);
			return;
		}

		string vestPath;
		foreach (GDC_LoadoutWornSlot worn : rifleman.m_aWorn)
		{
			if (worn && worn.m_sSlotName == "Vest" && !worn.m_Prefab.IsEmpty())
				vestPath = "Vest/" + FilePath.StripPath(worn.m_Prefab.GetPath());
		}

		bool vestGeneral;
		bool vestHoldsNothing;
		int pouches;
		foreach (GDC_LoadoutStorageNode node : rifleman.m_aNodes)
		{
			if (!node)
				continue;

			if (GDC_LoadoutUtils.SamePath(node.m_sPath, vestPath) && node.IsGeneral())
				vestGeneral = true;

			if (GDC_LoadoutUtils.SamePath(node.m_sPath, vestPath) && node.m_bHoldsNothing)
				vestHoldsNothing = true;

			if (GDC_LoadoutUtils.SamePath(node.m_sParentPath, vestPath) && node.IsGeneral())
				pouches++;
		}

		bool vestContainer;
		foreach (GDC_LoadoutContainer container : rifleman.m_aContainers)
		{
			if (container && GDC_LoadoutUtils.SamePath(container.m_sNodePath, vestPath) && GDC_LoadoutUtils.IsGeneralPurpose(container.m_iTargetPurpose))
				vestContainer = true;
		}

		Check("editor.holds_nothing_node", vestHoldsNothing && !vestGeneral && !vestContainer && pouches >= 3, string.Format("%1: holds nothing %2, general %3, container %4, %5 pouches", vestPath, vestHoldsNothing, vestGeneral, vestContainer, pouches));

		// items aimed at the belt itself: flagged, then moved by Fix Overflow
		GDC_LoadoutContainer lost = new GDC_LoadoutContainer();
		lost.m_sTargetStorage = vestPath;
		lost.AddItem(MAGAZINE, 2);
		rifleman.m_aContainers.Insert(lost);

		array<string> warnings = {};
		array<string> notSpawned = {};
		GDC_LoadoutAnalysis.Check(rifleman.m_aContainers, rifleman.m_aNodes, rifleman.m_aWeapons, warnings, null, notSpawned);
		string flagged = SCR_StringHelper.Join(" | ", notSpawned);
		Check("editor.holds_nothing_flagged", notSpawned.Count() == 1 && flagged.Contains("holds nothing itself") && lost.m_sLabel.Contains("NOT SPAWNED"), lost.m_sLabel + " / " + flagged);

		array<ref GDC_LoadoutItem> unplacedItems = {};
		array<string> report = {};
		int unplaced;
		int taken = GDC_LoadoutStorageTree.FixOverflow(rifleman.m_aContainers, rifleman.m_aNodes, "Vest,ArmoredVest,Jacket,Pants,Back", new GDC_LoadoutItemCache(), unplacedItems, report, unplaced);
		Check("editor.holds_nothing_fix", taken >= 2 && lost.CountItems() == 0, string.Format("taken %1, left %2, unplaced %3: %4", taken, lost.CountItems(), unplaced, SCR_StringHelper.Join(" | ", report)));

		// 'Refresh Containers' moves them to 'Items To Distribute' and says why
		lost.AddItem(MAGAZINE, 1);
		array<ref GDC_LoadoutItem> toDistribute = {};
		report.Clear();
		GDC_LoadoutStorageTree.Remap(rifleman.m_aContainers, rifleman.m_aNodes, toDistribute, report);
		string moved = SCR_StringHelper.Join(" | ", report);
		bool magazineListed;
		foreach (GDC_LoadoutItem listed : toDistribute)
		{
			if (listed && listed.m_Prefab == MAGAZINE && listed.m_iCount == 1)
				magazineListed = true;
		}

		Check("editor.holds_nothing_refresh", magazineListed && lost.CountItems() == 0 && moved.Contains("holds nothing itself"), moved);

		// the ALICE backpack: cloth node and a main compartment of its own
		array<ref GDC_LoadoutWornSlot> backpack = { GDC_LoadoutWornSlot.Create("Back", "{5C5C6EE05EE2FF1A}Prefabs/Items/Equipment/Backpacks/Backpack_ALICE_Medium_assembled.et") };
		array<ref GDC_LoadoutStorageNode> backpackNodes = {};
		GDC_LoadoutStorageTree.CollectNodes(backpack, backpackNodes);
		float capacity = -1;
		foreach (GDC_LoadoutStorageNode backpackNode : backpackNodes)
		{
			if (backpackNode && backpackNode.IsGeneral() && backpackNode.m_sParentPath.IsEmpty() && backpackNode.m_bCapacityKnown)
				capacity = backpackNode.m_fCapacity;
		}

		Check("editor.cloth_node_backpack", capacity == 10000, capacity.ToString());
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckKind(string name, ResourceName prefab, GDC_ELoadoutCatalogKind kind, string key, GDC_LoadoutItemCache cache)
	{
		GDC_LoadoutCatalogEntry entry = GDC_LoadoutCatalog.Classify(prefab, cache);
		if (!entry)
		{
			Check(name, false, prefab + " not classified");
			return;
		}

		Check(name, entry.m_eKind == kind && (key.IsEmpty() || entry.m_sKey == key) && !entry.m_sKey.IsEmpty() == (kind != GDC_ELoadoutCatalogKind.ITEM),
			string.Format("%1 kind %2 key '%3'", prefab, typename.EnumToString(GDC_ELoadoutCatalogKind, entry.m_eKind), entry.m_sKey));
	}

	//------------------------------------------------------------------------------------------------
	protected static bool HasEntry(notnull array<GDC_LoadoutCatalogEntry> entries, ResourceName prefab)
	{
		foreach (GDC_LoadoutCatalogEntry entry : entries)
		{
			if (entry.m_Prefab == prefab)
				return true;
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Changes Apply would write into the prefab for the loadout, null on error
	protected static GDC_LoadoutPlan PlanOf(GDC_LoadoutAnalysis loadout)
	{
		if (!loadout)
			return null;

		GDC_LoadoutPlan plan = new GDC_LoadoutPlan();
		array<string> errors = {};
		if (!GDC_LoadoutPrefabIO.Plan(loadout.m_Snapshot, loadout.m_aWorn, loadout.m_aWeapons, loadout.m_aGadgets, loadout.m_aContainers, true, plan, errors))
			return null;

		return plan;
	}

	//------------------------------------------------------------------------------------------------
	protected static string PlanDetail(GDC_LoadoutPlan plan, notnull array<string> report)
	{
		if (!plan)
			return "plan failed";

		return string.Format("%1 changes (%2), report: %3", plan.m_aChanges.Count(), SCR_StringHelper.Join(" | ", plan.m_aChanges), SCR_StringHelper.Join(" | ", report));
	}

	//------------------------------------------------------------------------------------------------
	protected static int CountItems(GDC_LoadoutAnalysis loadout)
	{
		int count;
		foreach (GDC_LoadoutContainer container : loadout.m_aContainers)
		{
			if (container)
				count += container.CountItems();
		}

		return count;
	}

	//------------------------------------------------------------------------------------------------
	protected static GDC_LoadoutAnalysis ReadTest(string name)
	{
		return GDC_LoadoutAnalysis.ReadPrefab(Workbench.GetResourceName(CHARACTERS + name + ".et"));
	}

	//------------------------------------------------------------------------------------------------
	protected static string WeaponLabel(GDC_LoadoutAnalysis loadout)
	{
		if (!loadout)
			return string.Empty;

		foreach (GDC_LoadoutWeaponSlot weapon : loadout.m_aWeapons)
		{
			if (weapon && weapon.m_sKey.EndsWith(":0"))
				return weapon.m_sLabel;
		}

		return string.Empty;
	}

	//------------------------------------------------------------------------------------------------
	protected static string LoadoutDetail(GDC_LoadoutAnalysis loadout)
	{
		if (!loadout)
			return "not readable";

		return string.Format("spare %1, over limit %2, not on gear %3, missing %4, weight %5 / %6", loadout.GetPrimarySpareMagazines(),
			loadout.m_aOverLimit.Count(), loadout.m_aNotOnGear.Count(), loadout.m_aMissing.Count(), loadout.GetTotalWeight(), loadout.m_fMaxWeight);
	}
}
#endif
