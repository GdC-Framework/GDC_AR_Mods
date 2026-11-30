// GDC_MissionTest_PDP.c
// Path in mod: Scripts/Game/GDC/MissionTests/Missions/GDC_MissionTest_PDP.c

//! A Scenario Framework slot of the base wake-up, followed from the first shot.
class GDC_PDPWave
{
	string m_sSlot;
	string m_sSpawnPoint;
	int m_iExpectedMembers;
	bool m_bWoken;
	float m_fSpawnTime = -1;
	vector m_vSpawnPos;
	SCR_AIGroup m_Group;
}

//! Automated test of the mission "Puree de poix" (worlds/tanin69/_En cours/Puree de poix, Kolguyev).
//! Needs two clients: the first one takes the FIA Pilot slot (aSokol, always wounded), the second one
//! the TL of bVoron. Both are made invulnerable once the start wounds have been checked.
//! Real mission delays are kept (about 40 min), or shortened by -TimeScale (T(), TI()): search zone, reinforcements
//! at +420 s, ambient helicopter, first shot at the air base, the four wake-up waves. The fog lift (7:00, 48 min
//! after the game start, over 15 min) is always shortened: the test checks its delays in the lobby, then sets
//! FOG_TEST_*.
class GDC_MissionTest_PDP : GDC_MissionTest
{
	protected const FactionKey ENEMY_FACTION = "USSR";
	protected const int EXPECTED_AI_AT_START = 23; // crash site 4 + 4 + 6, UAZ 2, base guards 5, base patrol 2
	protected const float SAMPLE_PERIOD = 5;

	protected const float REINFORCEMENT_DELAY = 420;
	protected const float WAVE1_MIN = 60;
	protected const float WAVE1_MAX = 90;
	protected const float WAVE2_AFTER_WAVE1 = 90;
	protected const float WAVE3_AFTER_WAVE2 = 30;
	protected const float WAVE4_DELAY = 300;
	protected const float TIMING_MARGIN = 8;
	protected const float BTR_TO_BASE_DELAY = 1200;
	// Fog lift in the mission: event PDP_FogLiftAt7 (game start at 6:12, lift at 7:00), then PDP_FogLiftTrigger
	protected const float FOG_LIFT_DELAY = 2880;
	protected const float FOG_DURATION = 900;
	// Same steps, shortened by the test
	protected const float FOG_TEST_DELAY = 60;
	protected const float FOG_TEST_DURATION = 120;

	protected const string WOKEN_A = "PDP_Character_USSR_Woken_A";
	protected const string WOKEN_B = "PDP_Character_USSR_Woken_B";
	protected const string WOKEN_C = "PDP_Character_USSR_Woken_C";

	protected int m_iPilotId;
	protected int m_iLeaderId;
	protected IEntity m_Pilot;
	protected IEntity m_Leader;

	protected int m_iMaxAI;
	protected float m_fOnSiteTime = -1;
	protected float m_fAlertTime = -1;
	protected bool m_bAlertForced;
	protected float m_fGameStartTime = -1;
	protected int m_iGameStartClock = -1; // game clock at the game start, in minutes
	protected float m_fFogStart;
	protected float m_fFogLiftTime;
	protected bool m_bSampling;
	protected bool m_bSlotsApplied;
	protected float m_fWavesDoneTime = -1;

	// Ambient helicopter, sampled from its spawn to its despawn
	protected IEntity m_Heli;
	protected float m_fHeliSpawnTime = -1;
	protected float m_fHeliDespawnTime = -1;
	protected float m_fHeliMaxHeight;
	protected float m_fHeliMinOrbitDistance = 1000000;

	protected ref array<ref GDC_PDPWave> m_aWaves = {};

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "Puree de poix";
	}

	//------------------------------------------------------------------------------------------------
	override protected void RunStep(int step)
	{
		switch (step)
		{
			case 1: WaitForPlayers(); return;
			case 2: CheckLobby(); return;
			case 3: TakeSlots(); return;
			case 4: AdvanceLobby(); NextStep(8); return;
			case 5: AdvanceLobby(); NextStep(3); return;
			case 6: WaitForControl(); return;
			case 7: CheckStartWounds(); return;
			case 8: WaitForFogLift(); return;
			case 9: CheckFogStarted(); return;
			case 10: CheckFogFading(); return;
			case 11: CheckFogDone(); return;
			case 12: GoToSearchZone(); return;
			case 13: WaitOnSite(); return;
			case 14: CheckNoAlertAtCrashSite(); return;
			case 15: WaitForReinforcements(); return;
			case 16: CheckReinforcements(); return;
			case 17: CheckLightsAndGoToBase(); return;
			case 18: WaitForBaseAlert(); return;
			case 19: WatchWaves(); return;
			case 20: CheckWavesLeftBuildings(); return;
			case 21: WaitForBtrToBase(); return;
			case 22: CheckBtrToBase(); return;
			case 23: DestroyHeli(); return;
			case 24: CheckFallback(); return;
			case 25: KillPilot(); return;
			case 26: CheckHalfLost(); return;
			case 27: FinalReport(); return;
		}
	}

	// ----- Lobby ----------------------------------------------------------------------------------

	//------------------------------------------------------------------------------------------------
	protected void WaitForPlayers()
	{
		if (GetPlayerCount() >= 2 && GetGameState() != SCR_EGameModeState.NULL)
		{
			m_iPilotId = GetPlayerId(0);
			m_iLeaderId = GetPlayerId(1);
			Info(string.Format("Players connected: pilot = %1, Voron TL = %2", m_iPilotId, m_iLeaderId));
			// Leaves time to the pregame spawners (crates, chutes, UAZ crew) and to the clients' lobby menus
			NextStep(15);
			return;
		}

		if (StepElapsed() > 600)
		{
			Check("Two players connected", false, string.Format("%1 after 600 s", GetPlayerCount()));
			Finish();
			return;
		}

		RepeatStep(2);
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckLobby()
	{
		Info("Game state " + typename.EnumToString(SCR_EGameModeState, GetGameState()));
		CheckNamedEntities();
		CheckTeam();
		CheckCrates();
		CheckEnemiesAtStart();
		CheckWokenPrefabs();
		ShortenFogLift();

		if (GetGameState() == SCR_EGameModeState.PREGAME)
			AdvanceLobby();

		NextStep(3);
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckNamedEntities()
	{
		array<string> names = {
			"TILW_MF", "PDP_StartWounds", "PDP_SearchZoneTrigger", "PDP_BaseFirstShot", "Mi8MT_armed1",
			"aSokol", "bVoron", "cGrach", "Spawn_UAZ1", "Spawn_BTR1",
			"PDP_Grp_Defend1", "PDP_Grp_Patrol1", "PDP_Grp_Patrol2", "PDP_Grp_Rfl1", "PDP_Grp_PatrolBase",
			"PDP_Guard1", "PDP_Guard2", "PDP_Guard3", "PDP_Guard4", "PDP_Guard5",
			"PDP_RdmBTR1", "PDP_RdmBTR2", "PDP_RdmBTR3", "PDP_RdmBTR4", "PDP_RdmBTR5", "PDP_RdmBTR6",
			"PDP_HeliSlot", "PDP_WakeTrigger", "PDP_Grp_Wake1", "PDP_Grp_Wake2", "PDP_Grp_Wake3", "PDP_Grp_Wake4",
			"PDP_FogLiftLayer"
		};
		CheckEntitiesExist(names);

		array<string> flags = {"PDP_PLAYERS_ON_SITE", "PDP_REINFORCEMENTS", "PDP_HELI", "PDP_BASE_ALERT", "PDP_PLAYERS_NEAR_BASE"};
		array<string> setFlags = {};
		foreach (string flag : flags)
		{
			if (IsFlagSet(flag))
				setFlags.Insert(flag);
		}

		Check("No mission flag set before the game", setFlags.IsEmpty(), JoinStrings(setFlags));
	}

	//------------------------------------------------------------------------------------------------
	//! Slots and loadouts of the 14 players' characters.
	protected void CheckTeam()
	{
		PS_PlayableManager manager = PS_PlayableManager.GetInstance();
		CheckInt("Playable slots", manager.GetPlayables().Count(), 14);

		CheckGroup("aSokol", "SL,Medic,Pilot");
		CheckGroup("bVoron", "TL,MG,AMG,Rifleman,Rifleman,Rifleman");
		CheckGroup("cGrach", "TL,AT,AAT,Rifleman,Rifleman");
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckGroup(string groupName, string expectedRoles)
	{
		array<IEntity> members = {};
		GetGroupMembers(SCR_AIGroup.Cast(Find(groupName)), members);

		array<string> roles = {};
		foreach (IEntity member : members)
		{
			string role = GetRole(member);
			roles.Insert(role);
			CheckMember(groupName, role, member);
		}

		array<string> expected = {};
		expectedRoles.Split(",", expected, true);
		array<string> sortedRoles = {};
		sortedRoles.Copy(roles);
		sortedRoles.Sort();
		expected.Sort();
		Check(groupName + " roles", JoinStrings(sortedRoles) == JoinStrings(expected), JoinStrings(roles));
	}

	//------------------------------------------------------------------------------------------------
	//! \return Role read from the mission prefab name, e.g. "TL" for PDP_Character_FIA_TL.et
	protected string GetRole(IEntity character)
	{
		string prefab = GetPrefabName(character);
		int start = prefab.IndexOf("PDP_Character_FIA_");
		int end = prefab.IndexOf(".et");
		if (start < 0 || end < 0)
			return "?" + prefab;

		start += 18;
		return prefab.Substring(start, end - start);
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckMember(string groupName, string role, IEntity member)
	{
		string label = groupName + " " + role;
		array<IEntity> items = {};
		GetInventoryItems(member, items);

		// Common kit of PDP_Character_FIA_Base
		Check(label + " field dressing", CountItems(items, "FieldDressing_USSR_01") >= 1);
		CheckInt(label + " tourniquet", CountItems(items, "Tourniquet_USSR_01"), 1);
		CheckInt(label + " bayonet", CountItems(items, "Bayonet_6Kh4"), 1);
		CheckInt(label + " map", CountItems(items, "PaperMap_01_folded_FIA"), 1);
		CheckInt(label + " compass", CountItems(items, "Compass_Adrianov"), 1);

		int expectedRadios;
		if (role == "SL" || role == "Medic" || role == "TL")
			expectedRadios = 1;

		CheckInt(label + " R-148", CountItems(items, "Radio_R148_FIA"), expectedRadios);

		if (role == "SL")
		{
			CheckInt(label + " PM", CountItems(items, "Handgun_PM"), 1);
			CheckInt(label + " smoke", CountItems(items, "Smoke_RDG2"), 1);
		}
		else if (role == "Medic")
		{
			CheckInt(label + " medical backpack", CountItems(items, "Backpack_Medical_Soviet_02"), 1);
			CheckInt(label + " dressings (10 + 1)", CountItems(items, "FieldDressing_USSR_01"), 11);
			CheckInt(label + " saline", CountItems(items, "SalineBag_USSR_01"), 2);
			CheckInt(label + " morphine", CountItems(items, "MorphineInjection_01"), 5);
		}
		else if (role == "Pilot")
		{
			CheckInt(label + " ZSh-5 helmet", CountItems(items, "Helmet_ZSh5_01"), 1);
			if (!m_Pilot)
				m_Pilot = member;
		}
		else if (role == "TL")
		{
			CheckInt(label + " RGD-5", CountItems(items, "Grenade_RGD5"), 1);
			if (groupName == "bVoron")
				m_Leader = member;
		}
		else if (role == "MG")
		{
			CheckInt(label + " PKM", CountItems(items, "MG_PKM"), 1);
			CheckInt(label + " PM", CountItems(items, "Handgun_PM"), 1);
		}
		else if (role == "AMG")
		{
			CheckInt(label + " M70 backpack", CountItems(items, "Backpack_M70"), 1);
			CheckInt(label + " PK box", CountItems(items, "Box_762x54_PK"), 1);
		}
		else if (role == "AT")
		{
			CheckInt(label + " RPG-7", CountItems(items, "Launcher_RPG7"), 1);
		}
		else if (role == "Rifleman")
		{
			CheckInt(label + " RGD-5", CountItems(items, "Grenade_RGD5"), 1);
			CheckInt(label + " AK-74", CountItems(items, "Rifle_AK74"), 1);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! One supply crate and one document crate, drawn among 4 points each, with their contents and chute.
	protected void CheckCrates()
	{
		CheckCrate("Supplies", "PDP_CrateSupplies");
		CheckCrate("Documents", "PDP_CrateDocuments");

		IEntity supplies = Find("PDP_CrateSupplies");
		CheckContents("Supply crate", supplies, "Magazine_545x39_AK_30rnd_Ball", 50);
		CheckContents("Supply crate", supplies, "Box_762x54_PK", 5);
		CheckContents("Supply crate", supplies, "Grenade_RGD5", 10);
		CheckContents("Supply crate", supplies, "Launcher_RPG7", 2);
		CheckContents("Supply crate", supplies, "Ammo_Rocket_PG7VL", 8);
		CheckContents("Supply crate", supplies, "Backpack_Veshmeshok", 3);
		CheckContents("Supply crate", supplies, "Backpack_RPG_Gunner", 1);
		CheckContents("Supply crate", supplies, "Backpack_RPG_Assistant", 1);
		CheckContents("Supply crate", supplies, "Radio_R148_FIA", 4);

		IEntity documents = Find("PDP_CrateDocuments");
		CheckContents("Document crate", documents, "IntelligenceFolder", 1);
		CheckContents("Document crate", documents, "SalineBag_USSR_01", 10);
		CheckContents("Document crate", documents, "FieldDressing_USSR_01", 40);
		CheckContents("Document crate", documents, "AmmoniumCarbonate", 10);
		CheckContents("Document crate", documents, "MedicalKit_01_FIA", 1);
		CheckContents("Document crate", documents, "MorphineInjection_01", 10);
		CheckContents("Document crate", documents, "Backpack_Medical_Soviet_02", 2);
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckCrate(string kind, string crateName)
	{
		string upper = kind;
		upper.ToUpper();
		array<int> drawn = {};
		for (int i = 1; i <= 4; i++)
		{
			if (IsFlagSet(string.Format("PDP_%1_%2", upper, i)))
				drawn.Insert(i);
		}

		if (!CheckInt(kind + " crate points drawn", drawn.Count(), 1))
			return;

		IEntity spawner = Find(string.Format("PDP_Spawn%1_%2", kind, drawn[0]));
		IEntity crate = Find(crateName);
		Check(string.Format("%1 crate at point %2", kind, drawn[0]), crate && spawner && vector.Distance(crate.GetOrigin(), spawner.GetOrigin()) < 3, string.Format("crate %1", crate != null));

		IEntity chuteSpawner = Find(string.Format("PDP_SpawnChute%1_%2", kind, drawn[0]));
		IEntity chute;
		if (chuteSpawner)
			chute = FindNear(chuteSpawner.GetOrigin(), 5, "PDP_Parachute");

		Check(string.Format("%1 parachute at point %2", kind, drawn[0]), chute != null);
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckContents(string label, IEntity crate, string prefabPart, int expected)
	{
		int count;
		BaseInventoryStorageComponent storage;
		if (crate)
			storage = BaseInventoryStorageComponent.Cast(crate.FindComponent(BaseInventoryStorageComponent));

		if (storage)
		{
			array<IEntity> contents = {};
			storage.GetAll(contents);
			count = CountItems(contents, prefabPart);
		}

		CheckInt(string.Format("%1 %2", label, prefabPart), count, expected);
	}

	//------------------------------------------------------------------------------------------------
	protected IEntity m_FoundEntity;
	protected string m_sSearchedPrefab;

	protected IEntity FindNear(vector position, float radius, string prefabPart)
	{
		m_FoundEntity = null;
		m_sSearchedPrefab = prefabPart;
		GetGame().GetWorld().QueryEntitiesBySphere(position, radius, OnQueryEntity, null, EQueryEntitiesFlags.ALL);
		return m_FoundEntity;
	}

	protected bool OnQueryEntity(IEntity entity)
	{
		if (!GetPrefabName(entity).Contains(m_sSearchedPrefab))
			return true;

		m_FoundEntity = entity;
		return false;
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckEnemiesAtStart()
	{
		array<IEntity> enemies = {};
		m_iMaxAI = GetAICharacters(ENEMY_FACTION, enemies);
		CheckInt("Enemy AI at start", m_iMaxAI, EXPECTED_AI_AT_START);

		CheckSlotGroup("Base guard 1", "PDP_Guard1", 1);
		CheckSlotGroup("Base patrol", "PDP_Grp_PatrolBase", 2);
		CheckSlotGroup("Crash site defenders", "PDP_Grp_Defend1", 4);
		CheckSlotGroup("Crash site patrol 1", "PDP_Grp_Patrol1", 4);
		CheckSlotGroup("Crash site patrol 2", "PDP_Grp_Patrol2", 6);

		array<string> notYet = {"PDP_Grp_Rfl1", "PDP_Grp_Wake1", "PDP_Grp_Wake2", "PDP_Grp_Wake3", "PDP_Grp_Wake4", "PDP_HeliSlot"};
		array<string> spawned = {};
		foreach (string slotName : notYet)
		{
			if (GetSlotEntity(slotName))
				spawned.Insert(slotName);
		}

		Check("Reinforcements, wake-up waves and helicopter not spawned", spawned.IsEmpty(), JoinStrings(spawned));
		CheckInt("Random BTRs not spawned", CountRandomBTRs(), 0);
	}

	//------------------------------------------------------------------------------------------------
	//! The woken soldiers must not inherit the vanilla rifleman's random variant (fully equipped)
	protected void CheckWokenPrefabs()
	{
		array<ResourceName> prefabs = {
			"{93E562CAE8B1D0E2}worlds/tanin69/_En cours/Puree de poix/Prefabs/Characters/PDP_Character_USSR_Woken_A.et",
			"{FFB1562A54755FCC}worlds/tanin69/_En cours/Puree de poix/Prefabs/Characters/PDP_Character_USSR_Woken_B.et",
			"{1A2D1AD35890C8A7}worlds/tanin69/_En cours/Puree de poix/Prefabs/Characters/PDP_Character_USSR_Woken_C.et"
		};
		foreach (ResourceName prefab : prefabs)
		{
			Check(FilePath.StripPath(prefab) + " has no random variant", !SCR_EditableEntityComponentClass.HasVariants(prefab));
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void TakeSlots()
	{
		Check("Pilot slot taken by the first player", AssignSlot(m_iPilotId, m_Pilot));
		Check("Voron TL slot taken by the second player", AssignSlot(m_iLeaderId, m_Leader));
		Info("Game state " + typename.EnumToString(SCR_EGameModeState, GetGameState()));
		NextStep(5);
	}

	//------------------------------------------------------------------------------------------------
	protected void WaitForControl()
	{
		bool pilotReady = GetPlayerEntity(m_iPilotId) == m_Pilot;
		bool leaderReady = GetPlayerEntity(m_iLeaderId) == m_Leader;
		if (pilotReady && leaderReady)
		{
			Check("Game state GAME", GetGameState() == SCR_EGameModeState.GAME, typename.EnumToString(SCR_EGameModeState, GetGameState()));
			Check("Players control their slot", true, string.Format("%1 s", Math.Round(StepElapsed())));
			m_fGameStartTime = Now();
			m_iGameStartClock = GetClockMinutes();
			// Delays are measured from when these flags are raised, whatever step the test is in
			WatchFlag("PDP_PLAYERS_ON_SITE");
			WatchFlag("PDP_REINFORCEMENTS");
			WatchFlag("PDP_BASE_ALERT");
			WatchFlag("PDP_BTR_TO_BASE");
			// Not invulnerable yet: the start wounds come first
			StartSampling();
			NextStep(1);
			return;
		}

		if (StepElapsed() > 20 && !m_bSlotsApplied)
		{
			m_bSlotsApplied = true;
			PS_PlayableManager.GetInstance().ApplyPlayable(m_iPilotId);
			PS_PlayableManager.GetInstance().ApplyPlayable(m_iLeaderId);
			Warn("Slots applied by the server, the clients did not take them");
		}

		if (StepElapsed() > 60)
		{
			Check("Players control their slot", false, string.Format("pilot %1, TL %2, state %3", pilotReady, leaderReady, typename.EnumToString(SCR_EGameModeState, GetGameState())));
			Finish();
			return;
		}

		RepeatStep(1);
	}

	// ----- Start wounds ---------------------------------------------------------------------------

	//------------------------------------------------------------------------------------------------
	//! GDC_StartWoundsEntity: the pilot only, one arm, bleeding; nobody else, never the head, torso or legs.
	protected void CheckStartWounds()
	{
		int pilotParts = CountWoundedParts(m_Pilot);
		if (pilotParts == 0 && StepElapsed() < 15)
		{
			RepeatStep(0.5);
			return;
		}

		bool pilotArm = IsGroupWounded(m_Pilot, ECharacterHitZoneGroup.LEFTARM) || IsGroupWounded(m_Pilot, ECharacterHitZoneGroup.RIGHTARM);
		Check("Pilot wounded", pilotParts > 0, string.Format("%1 s after control", Math.Round(StepElapsed())));
		Check("Pilot wounded on one arm only", pilotParts == 1 && pilotArm, string.Format("%1 wounded part(s)", pilotParts));
		Check("Voron TL not wounded", CountWoundedParts(m_Leader) == 0 && !IsLegWounded(m_Leader));
		Check("Pilot bleeding", IsBleeding(m_Pilot) == 1);
		CheckInt("Voron TL not bleeding", IsBleeding(m_Leader), 0);
		Check("Pilot conscious", !IsUnconscious(m_Pilot));

		SetInvulnerable(m_Pilot);
		SetInvulnerable(m_Leader);
		NextStep(2);
	}

	//------------------------------------------------------------------------------------------------
	protected bool IsUnconscious(IEntity character)
	{
		SCR_ChimeraCharacter chimera = SCR_ChimeraCharacter.Cast(character);
		return chimera && chimera.GetCharacterController() && chimera.GetCharacterController().IsUnconscious();
	}

	//------------------------------------------------------------------------------------------------
	protected int CountWoundedParts(IEntity character)
	{
		array<ECharacterHitZoneGroup> groups = {
			ECharacterHitZoneGroup.LEFTARM, ECharacterHitZoneGroup.RIGHTARM, ECharacterHitZoneGroup.HEAD,
			ECharacterHitZoneGroup.UPPERTORSO, ECharacterHitZoneGroup.LOWERTORSO
		};
		int count;
		foreach (ECharacterHitZoneGroup group : groups)
		{
			if (IsGroupWounded(character, group))
				count++;
		}

		return count;
	}

	//------------------------------------------------------------------------------------------------
	protected bool IsLegWounded(IEntity character)
	{
		return IsGroupWounded(character, ECharacterHitZoneGroup.LEFTLEG) || IsGroupWounded(character, ECharacterHitZoneGroup.RIGHTLEG);
	}

	//------------------------------------------------------------------------------------------------
	protected bool IsGroupWounded(IEntity character, ECharacterHitZoneGroup group)
	{
		SCR_CharacterDamageManagerComponent damageManager = GetDamageManager(character);
		if (!damageManager)
			return false;

		array<HitZone> hitZones = {};
		damageManager.GetHitZonesOfGroupFromOwner(group, hitZones);
		foreach (HitZone hitZone : hitZones)
		{
			if (hitZone.GetHealthScaled() < 0.99)
				return true;
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	protected int IsBleeding(IEntity character)
	{
		SCR_CharacterDamageManagerComponent damageManager = GetDamageManager(character);
		if (damageManager && damageManager.IsBleeding())
			return 1;

		return 0;
	}

	//------------------------------------------------------------------------------------------------
	protected SCR_CharacterDamageManagerComponent GetDamageManager(IEntity character)
	{
		SCR_ChimeraCharacter chimera = SCR_ChimeraCharacter.Cast(character);
		if (!chimera)
			return null;

		return SCR_CharacterDamageManagerComponent.Cast(chimera.GetDamageManager());
	}

	// ----- Crash site and reinforcements ----------------------------------------------------------

	//------------------------------------------------------------------------------------------------
	protected void GoToSearchZone()
	{
		CheckRadio("Voron TL", m_iLeaderId, CVON_ERadioType.SHORT, "31000");
		Check("Pilot has no radio", GetPlayerRadio(m_iPilotId, CVON_ERadioType.SHORT) == null);

		vector zone = Find("PDP_SearchZoneTrigger").GetOrigin();
		MoveTo(m_iPilotId, GroundPosition(zone[0] + 2, zone[2]));
		MoveTo(m_iLeaderId, GroundPosition(zone[0] - 2, zone[2]));
		NextStep(1);
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckRadio(string label, int playerId, CVON_ERadioType radioType, string frequency)
	{
		CVON_RadioComponent radio = GetPlayerRadio(playerId, radioType);
		string tuned = "no radio";
		if (radio)
			tuned = radio.m_sFrequency;

		Check(string.Format("%1 %2 radio tuned", label, typename.EnumToString(CVON_ERadioType, radioType)), tuned == frequency, string.Format("%1, expected %2", tuned, frequency));
	}

	//------------------------------------------------------------------------------------------------
	protected void MoveTo(int playerId, vector position)
	{
		SCR_PlayerController controller = SCR_PlayerController.Cast(GetGame().GetPlayerManager().GetPlayerController(playerId));
		if (controller)
			controller.GDC_TestMove(position);
	}

	//------------------------------------------------------------------------------------------------
	//! TILW faction trigger, capture time 5 s.
	protected void WaitOnSite()
	{
		if (IsFlagSet("PDP_PLAYERS_ON_SITE"))
		{
			m_fOnSiteTime = Now();
			Check("Flag PDP_PLAYERS_ON_SITE raised", true, string.Format("%1 s after the move", Math.Round(StepElapsed())));
			// The crash site AI shoot at the players: the base, 1.2 km away, must not wake up
			NextStep(60);
			return;
		}

		if (StepElapsed() > 30)
		{
			vector zone = Find("PDP_SearchZoneTrigger").GetOrigin();
			Check("Flag PDP_PLAYERS_ON_SITE raised", false, string.Format("after 30 s, pilot at %1 (zone %2)", Pos(m_Pilot.GetOrigin()), Pos(zone)));
			m_fOnSiteTime = Now();
			NextStep(60);
			return;
		}

		RepeatStep(1);
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckNoAlertAtCrashSite()
	{
		Check("Shots at the crash site do not wake the base", !IsFlagSet("PDP_BASE_ALERT"));
		NextStep(1);
	}

	//------------------------------------------------------------------------------------------------
	protected void WaitForReinforcements()
	{
		float elapsed = Now() - m_fOnSiteTime;
		if (IsFlagSet("PDP_REINFORCEMENTS"))
		{
			float delay = FlagSpan("PDP_PLAYERS_ON_SITE", m_fOnSiteTime, "PDP_REINFORCEMENTS");
			Check(string.Format("Reinforcements at +%1 s", T(REINFORCEMENT_DELAY)), Math.AbsFloat(delay - T(REINFORCEMENT_DELAY)) <= TIMING_MARGIN, string.Format("%1 s", Math.Round(delay)));
			Check("Flag PDP_HELI raised with the reinforcements", IsFlagSet("PDP_HELI"));
			NextStep(20);
			return;
		}

		if (elapsed > T(REINFORCEMENT_DELAY) + 60)
		{
			Check(string.Format("Reinforcements at +%1 s", T(REINFORCEMENT_DELAY)), false, string.Format("nothing after %1 s", Math.Round(elapsed)));
			NextStep(1);
			return;
		}

		RepeatStep(2);
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckReinforcements()
	{
		array<IEntity> members = {};
		CheckInt("BTR1 crew (TILW)", GetGroupMembers(SCR_AIGroup.Cast(Find("PDP_BTR1_Crew")), members), 3);
		CheckSlotGroup("Rifle squad Rfl1", "PDP_Grp_Rfl1", 6);

		CheckInt("Random BTRs spawned (50 % of 6)", CountRandomBTRs(), 3);
		for (int i = 1; i <= 6; i++)
		{
			IEntity btr = GetSlotEntity("PDP_RdmBTR" + i);
			if (!btr)
				continue;

			int crew = CountOccupants(btr);
			CheckInt(string.Format("PDP_RdmBTR%1 crew", i), crew, 3);
		}

		Check("Ambient helicopter spawned", m_Heli != null);
		if (m_Heli)
			Check("Ambient helicopter has its pilot", CountOccupants(m_Heli) >= 1, string.Format("%1 occupants", CountOccupants(m_Heli)));

		// Let the AI drivers settle before checking the lights
		NextStep(30);
	}

	//------------------------------------------------------------------------------------------------
	protected int CountRandomBTRs()
	{
		int count;
		for (int i = 1; i <= 6; i++)
		{
			if (GetSlotEntity("PDP_RdmBTR" + i))
				count++;
		}

		return count;
	}

	//------------------------------------------------------------------------------------------------
	protected int CountOccupants(IEntity vehicle)
	{
		BaseCompartmentManagerComponent manager = BaseCompartmentManagerComponent.Cast(vehicle.FindComponent(BaseCompartmentManagerComponent));
		if (!manager)
			return 0;

		int count;
		array<BaseCompartmentSlot> slots = {};
		manager.GetCompartments(slots);
		foreach (BaseCompartmentSlot slot : slots)
		{
			if (IsAlive(slot.GetOccupant()))
				count++;
		}

		return count;
	}

	//------------------------------------------------------------------------------------------------
	//! GDC_ScenarioFrameworkActionKeepLightsOff, then the players go to the air base, 5 m in front of a guard.
	protected void CheckLightsAndGoToBase()
	{
		for (int i = 1; i <= 6; i++)
		{
			IEntity btr = GetSlotEntity("PDP_RdmBTR" + i);
			if (!btr)
				continue;

			BaseLightManagerComponent lights = BaseLightManagerComponent.Cast(btr.FindComponent(BaseLightManagerComponent));
			Check(string.Format("PDP_RdmBTR%1 headlights off", i), lights && !lights.GetLightsState(ELightType.Head));
		}

		Check("Base still asleep before the players arrive", !IsFlagSet("PDP_BASE_ALERT"));

		// 5 m in front of guard 1, in plain view
		IEntity guard = GetSlotEntity("PDP_Guard1");
		vector front = Vector(7628, 0, 4766);
		if (guard)
			front = guard.GetOrigin() + guard.GetTransformAxis(2) * 5;

		MoveTo(m_iPilotId, GroundPosition(front[0] - 1, front[2]));
		MoveTo(m_iLeaderId, GroundPosition(front[0] + 1, front[2]));
		RecordGuardAmmo();
		NextStep(2);
	}

	// ----- Air base wake-up -----------------------------------------------------------------------

	//------------------------------------------------------------------------------------------------
	//! The guards see the players and shoot (AI shots must be detected, see GDC_FirstShotFlagEntity).
	protected void WaitForBaseAlert()
	{
		if (IsFlagSet("PDP_BASE_ALERT"))
		{
			m_fAlertTime = Now();
			Check("AI shot at the air base raises PDP_BASE_ALERT", true, string.Format("%1 s after the arrival", Math.Round(StepElapsed())));
			Info("PDP_PLAYERS_NEAR_BASE " + IsFlagSet("PDP_PLAYERS_NEAR_BASE"));
			InitWaves();
			NextStep(1);
			return;
		}

		if (Math.Mod(Math.Round(StepElapsed()), 30) == 0)
			Info("Guards: " + DescribeGuards());

		if (StepElapsed() > 240)
		{
			// Tells a guard that never fired from a shot that was not detected
			Check("AI shot at the air base raises PDP_BASE_ALERT", false, "no shot detected after 240 s; " + DescribeGuards());
			// Forced, to test the waves anyway
			m_bAlertForced = true;
			TILW_MissionFrameworkEntity.GetInstance().AdjustMissionFlag("PDP_BASE_ALERT", true);
			Warn("PDP_BASE_ALERT forced by the test");
			m_fAlertTime = Now();
			InitWaves();
			NextStep(1);
			return;
		}

		RepeatStep(1);
	}

	//------------------------------------------------------------------------------------------------
	protected ref array<int> m_aGuardAmmo = {};

	protected void RecordGuardAmmo()
	{
		m_aGuardAmmo.Clear();
		for (int i = 1; i <= 5; i++)
		{
			m_aGuardAmmo.Insert(GetAmmo(GetSlotEntity("PDP_Guard" + i)));
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Per guard: alive, rounds in the magazine (start -> now), group control mode, distance to the closest player
	protected string DescribeGuards()
	{
		string text;
		for (int i = 1; i <= 5; i++)
		{
			IEntity guard = GetSlotEntity("PDP_Guard" + i);
			if (!guard)
			{
				text += string.Format("G%1 none; ", i);
				continue;
			}

			string mode = "?";
			SCR_AIGroup group = GetCharacterGroup(guard);
			if (group)
			{
				SCR_AIGroupInfoComponent info = SCR_AIGroupInfoComponent.Cast(group.FindComponent(SCR_AIGroupInfoComponent));
				if (info)
					mode = typename.EnumToString(EGroupControlMode, info.GetGroupControlMode());
			}

			float distance = Math.Min(vector.Distance(guard.GetOrigin(), m_Pilot.GetOrigin()), vector.Distance(guard.GetOrigin(), m_Leader.GetOrigin()));
			text += string.Format("G%1 alive %2, ammo %3 -> %4, %5, %6 m; ", i, IsAlive(guard), m_aGuardAmmo[i - 1], GetAmmo(guard), mode, Math.Round(distance));
		}

		return text;
	}

	//------------------------------------------------------------------------------------------------
	//! Rounds in the current magazine of a character's weapon, -1 if none
	protected int GetAmmo(IEntity character)
	{
		if (!character)
			return -1;

		BaseWeaponManagerComponent weapons = BaseWeaponManagerComponent.Cast(character.FindComponent(BaseWeaponManagerComponent));
		if (!weapons || !weapons.GetCurrentWeapon())
			return -1;

		BaseMagazineComponent magazine = weapons.GetCurrentWeapon().GetCurrentMagazine();
		if (!magazine)
			return -1;

		return magazine.GetAmmoCount();
	}

	//------------------------------------------------------------------------------------------------
	protected void InitWaves()
	{
		AddWave("PDP_Grp_Wake1", "Wake_B1", 2, true);
		AddWave("PDP_Grp_Wake2", "Wake_B2", 5, true);
		AddWave("PDP_Grp_Wake3", "Wake_B3", 5, true);
		AddWave("PDP_Grp_Wake4", "Wake_B3", 6, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void AddWave(string slotName, string spawnPoint, int members, bool woken)
	{
		GDC_PDPWave wave = new GDC_PDPWave();
		wave.m_sSlot = slotName;
		wave.m_sSpawnPoint = spawnPoint;
		wave.m_iExpectedMembers = members;
		wave.m_bWoken = woken;
		IEntity slot = Find(slotName);
		if (slot)
			wave.m_vSpawnPos = slot.GetOrigin();

		m_aWaves.Insert(wave);
	}

	//------------------------------------------------------------------------------------------------
	protected void WatchWaves()
	{
		bool allSpawned = true;
		foreach (GDC_PDPWave wave : m_aWaves)
		{
			if (wave.m_fSpawnTime < 0)
			{
				wave.m_Group = GetSlotGroup(wave.m_sSlot);
				if (wave.m_Group)
				{
					wave.m_fSpawnTime = Now() - m_fAlertTime;
					// Inspected soon after the spawn: later the members fight and empty their magazines.
					// A group spawns its members one by one: leave the last one time to fill up.
					GetGame().GetCallqueue().CallLater(CheckWave, WAVE_CHECK_DELAY * 1000, false, m_aWaves.Find(wave) + 1, wave);
				}
			}

			if (wave.m_fSpawnTime < 0)
				allSpawned = false;
		}

		if (!allSpawned && Now() - m_fAlertTime < TI(WAVE4_DELAY) + 60)
		{
			RepeatStep(1);
			return;
		}

		// The last wave is inspected WAVE_CHECK_DELAY after its spawn
		if (m_fWavesDoneTime < 0)
		{
			m_fWavesDoneTime = Now();
			RepeatStep(WAVE_CHECK_DELAY + 1);
			return;
		}

		GDC_PDPWave wave1 = m_aWaves[0];
		GDC_PDPWave wave2 = m_aWaves[1];
		GDC_PDPWave wave3 = m_aWaves[2];
		GDC_PDPWave wave4 = m_aWaves[3];
		Check("Wave 1 at +60-90 s", wave1.m_fSpawnTime >= TI(WAVE1_MIN) - 1 && wave1.m_fSpawnTime <= TI(WAVE1_MAX) + TIMING_MARGIN, string.Format("%1 s", Math.Round(wave1.m_fSpawnTime)));
		Check("Wave 2 at wave 1 + 90 s", wave2.m_fSpawnTime >= 0 && Math.AbsFloat(wave2.m_fSpawnTime - wave1.m_fSpawnTime - TI(WAVE2_AFTER_WAVE1)) <= TIMING_MARGIN, string.Format("%1 s", Math.Round(wave2.m_fSpawnTime)));
		Check("Wave 3 at wave 2 + 30 s", wave3.m_fSpawnTime >= 0 && Math.AbsFloat(wave3.m_fSpawnTime - wave2.m_fSpawnTime - TI(WAVE3_AFTER_WAVE2)) <= TIMING_MARGIN, string.Format("%1 s", Math.Round(wave3.m_fSpawnTime)));
		Check("Wave 4 at +300 s", wave4.m_fSpawnTime >= 0 && Math.AbsFloat(wave4.m_fSpawnTime - TI(WAVE4_DELAY)) <= TIMING_MARGIN, string.Format("%1 s", Math.Round(wave4.m_fSpawnTime)));

		NextStep(60);
	}

	//------------------------------------------------------------------------------------------------
	protected static const float WAVE_CHECK_DELAY = 15;

	protected void CheckWave(int index, GDC_PDPWave wave)
	{
		string label = string.Format("Wave %1", index);
		array<IEntity> members = {};
		GetGroupMembers(wave.m_Group, members);
		// Members may already be dead: the invulnerable players shoot nobody, but count the group size at spawn
		CheckInt(label + " members", members.Count(), wave.m_iExpectedMembers);

		if (!wave.m_bWoken)
			return;

		foreach (IEntity member : members)
		{
			string prefab = GetPrefabName(member);
			array<IEntity> items = {};
			GetInventoryItems(member, items);
			int helmets = CountItems(items, "Helmet_SSh68");
			int armour = CountItems(items, "Vest_6B2");
			int rig = CountItems(items, "Vest_Lifchik");

			if (prefab.Contains(WOKEN_A))
				Check(label + " Woken_A: no helmet, 6B2 and Lifchik", helmets == 0 && armour == 1 && rig == 1, string.Format("helmet %1, 6B2 %2, Lifchik %3", helmets, armour, rig));
			else if (prefab.Contains(WOKEN_B))
				Check(label + " Woken_B: no helmet nor 6B2, Lifchik", helmets == 0 && armour == 0 && rig == 1, string.Format("helmet %1, 6B2 %2, Lifchik %3", helmets, armour, rig));
			else if (prefab.Contains(WOKEN_C))
			{
				int magazines = CountItems(items, "Magazine_545x39");
				Check(label + " Woken_C: no helmet, 6B2 nor Lifchik", helmets == 0 && armour == 0 && rig == 0, string.Format("helmet %1, 6B2 %2, Lifchik %3", helmets, armour, rig));
				Check(label + " Woken_C: 2 spare magazines", magazines >= 2 && magazines <= 3, string.Format("%1 AK magazines, the loaded one may count", magazines));
			}
			else
				Check(label + " member is a woken variant", false, prefab);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! 60 s after the last wave: every group must have left its spawn point (building door, navmesh).
	protected void CheckWavesLeftBuildings()
	{
		vector heli = Find("Mi8MT_armed1").GetOrigin();
		foreach (int i, GDC_PDPWave wave : m_aWaves)
		{
			vector position;
			if (!GetGroupPosition(wave.m_Group, position))
			{
				Info(string.Format("Wave %1: nobody left", i + 1));
				continue;
			}

			float moved = vector.DistanceXZ(position, wave.m_vSpawnPos);
			string detail = string.Format("%1 m from %2, %3 m from the Mi-8", Math.Round(moved), wave.m_sSpawnPoint, Math.Round(vector.DistanceXZ(position, heli)));
			if (moved >= 10)
				Check(string.Format("Wave %1 left its building", i + 1), true, detail);
			else
				Warn(string.Format("Wave %1 still near its spawn point: %2", i + 1, detail));
		}

		NextStep(1);
	}

	// ----- Fog lift -------------------------------------------------------------------------------

	//------------------------------------------------------------------------------------------------
	//! In the lobby: checks the mission's fog lift delays, then shortens them for the test.
	protected void ShortenFogLift()
	{
		TILW_MissionEvent fogEvent;
		TILW_MissionFrameworkEntity framework = TILW_MissionFrameworkEntity.GetInstance();
		if (framework)
		{
			foreach (TILW_MissionEvent missionEvent : framework.m_missionEvents)
			{
				if (missionEvent.m_name == "PDP_FogLiftAt7")
					fogEvent = missionEvent;
			}
		}

		if (!fogEvent)
		{
			Check("Event PDP_FogLiftAt7 found", false);
			return;
		}

		foreach (TILW_BaseInstruction instruction : fogEvent.m_instructions)
		{
			Check("PDP_FogLiftAt7 instruction at +2880 s", instruction.m_executionDelay == T(FOG_LIFT_DELAY), string.Format("%1: %2 s", instruction.Type(), instruction.m_executionDelay));
			instruction.m_executionDelay = FOG_TEST_DELAY;
		}

		GDC_ScenarioFrameworkActionFadeFog fade;
		IEntity trigger = Find("PDP_FogLiftTrigger");
		SCR_ScenarioFrameworkSlotTrigger slotTrigger;
		if (trigger)
			slotTrigger = SCR_ScenarioFrameworkSlotTrigger.Cast(trigger.FindComponent(SCR_ScenarioFrameworkSlotTrigger));

		// The fade is a "Finished" action of the trigger plugin: it only runs once the flag condition is met
		if (slotTrigger)
		{
			foreach (SCR_ScenarioFrameworkPlugin plugin : slotTrigger.m_aPlugins)
			{
				SCR_ScenarioFrameworkPluginTrigger pluginTrigger = SCR_ScenarioFrameworkPluginTrigger.Cast(plugin);
				if (!pluginTrigger)
					continue;

				foreach (SCR_ScenarioFrameworkActionBase action : pluginTrigger.m_aFinishedActions)
				{
					if (!fade)
						fade = GDC_ScenarioFrameworkActionFadeFog.Cast(action);
				}
			}
		}

		if (!fade)
		{
			Check("PDP_FogLiftTrigger fades the fog", false);
			return;
		}

		Check("Fog fades over 900 s", fade.m_fDuration == T(FOG_DURATION) && fade.m_fTargetFogAmount == 0, string.Format("%1 s to %2", fade.m_fDuration, fade.m_fTargetFogAmount));
		fade.m_fDuration = FOG_TEST_DURATION;
		Info(string.Format("Fog lift shortened for the test: +%1 s, over %2 s", FOG_TEST_DELAY, FOG_TEST_DURATION));
	}

	//------------------------------------------------------------------------------------------------
	//! \return Game clock in minutes since midnight
	protected int GetClockMinutes()
	{
		ChimeraWorld world = GetGame().GetWorld();
		TimeContainer time = world.GetTimeAndWeatherManager().GetTime();
		return time.m_iHours * 60 + time.m_iMinutes;
	}

	//------------------------------------------------------------------------------------------------
	//! Event PDP_FogLiftAt7 (shortened): PDP_FOG_LIFT FOG_TEST_DELAY after the game start.
	//! The game clock must advance at real speed: the mission's 2880 s then lead from 6:12 to 7:00.
	//! A dedicated server does not compute the fog (it reads 0): what the players see is checked by the clients.
	protected void WaitForFogLift()
	{
		BaseWeatherManagerEntity weather = GetWeather();
		float elapsed = Now() - m_fGameStartTime;
		if (IsFlagSet("PDP_FOG_LIFT"))
		{
			int clockElapsed = GetClockMinutes() - m_iGameStartClock;
			int liftClock = m_iGameStartClock + Math.Round(FOG_LIFT_DELAY / 60);
			Check("Fog lift at the shortened delay after the game start", Math.AbsFloat(elapsed - FOG_TEST_DELAY) <= TIMING_MARGIN, string.Format("%1 s", Math.Round(elapsed)));
			Check("Game clock at real speed", Math.AbsFloat(clockElapsed - elapsed / 60) <= 1, string.Format("%1 min of game time in %2 s", clockElapsed, Math.Round(elapsed)));
			Check("Real fog lift at 7:00 on the game clock", liftClock == 7 * 60, string.Format("game start %1:%2 + 2880 s", m_iGameStartClock / 60, (m_iGameStartClock % 60).ToString(2)));
			m_fFogLiftTime = Now();
			NextStep(10);
			return;
		}

		if (weather.IsFogAmountOverridden())
		{
			Check("No fog lift before 7:00", false, string.Format("override on after %1 s, fog %2", Math.Round(elapsed), weather.GetFogAmount()));
			m_fFogLiftTime = Now();
			NextStep(10);
			return;
		}

		if (elapsed > FOG_TEST_DELAY + 60)
		{
			Check("Fog lift at the shortened delay after the game start", false, string.Format("no PDP_FOG_LIFT after %1 s", Math.Round(elapsed)));
			Finish();
			return;
		}

		RepeatStep(2);
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckFogStarted()
	{
		BaseWeatherManagerEntity weather = GetWeather();
		m_fFogStart = weather.GetFogAmount();
		Check("Fog override started at 7:00, from the Haze fog", weather.IsFogAmountOverridden() && m_fFogStart >= 0.7 && m_fFogStart <= 0.9, string.Format("fog %1", m_fFogStart));
		NextStep(50);
	}

	//------------------------------------------------------------------------------------------------
	//! Linear fade over FOG_TEST_DURATION: 50 s after the first reading, about 50 / 120 of the start value less.
	protected void CheckFogFading()
	{
		float elapsed = Now() - m_fFogLiftTime;
		float fog = GetWeather().GetFogAmount();
		float expected = m_fFogStart * (1 - 50.0 / FOG_TEST_DURATION);
		Check("Fog fading progressively", Math.AbsFloat(fog - expected) <= 0.03 && fog < m_fFogStart, string.Format("%1 after %2 s, expected about %3", fog, Math.Round(elapsed), expected));
		NextStep(FOG_TEST_DURATION - elapsed + 10);
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckFogDone()
	{
		BaseWeatherManagerEntity weather = GetWeather();
		Check("Fog lifted at the end of the fade", weather.GetFogAmount() <= 0.01 && weather.IsFogAmountOverridden(), string.Format("fog %1", weather.GetFogAmount()));
		NextStep(1);
	}

	//------------------------------------------------------------------------------------------------
	protected BaseWeatherManagerEntity GetWeather()
	{
		ChimeraWorld world = GetGame().GetWorld();
		return world.GetTimeAndWeatherManager();
	}

	// ----- Ambient helicopter and end -------------------------------------------------------------

	// ----- BTR dispatch, fallback, players lost -------------------------------------------------------

	//------------------------------------------------------------------------------------------------
	//! eturn Seconds from a start flag to an end flag, from their watched times (FlagTime); falls back on the
	//! time the test saw the start (fallbackStart) and on now
	protected float FlagSpan(string startFlag, float fallbackStart, string endFlag)
	{
		float start = FlagTime(startFlag);
		if (start < 0)
			start = fallbackStart;

		float end = FlagTime(endFlag);
		if (end < 0)
			end = Now();

		return end - start;
	}

	//------------------------------------------------------------------------------------------------
	//! Event PDP_BtrToBase: 1200 s after the first shot, one random BTR is sent to the air base.
	protected void WaitForBtrToBase()
	{
		float elapsed = Now() - m_fAlertTime;
		if (IsFlagSet("PDP_BTR_TO_BASE"))
		{
			float delay = FlagSpan("PDP_BASE_ALERT", m_fAlertTime, "PDP_BTR_TO_BASE");
			Check(string.Format("BTR to the base at +%1 s after the first shot", T(BTR_TO_BASE_DELAY)), Math.AbsFloat(delay - T(BTR_TO_BASE_DELAY)) <= TIMING_MARGIN, string.Format("%1 s", Math.Round(delay)));
			NextStep(5);
			return;
		}

		if (elapsed > T(BTR_TO_BASE_DELAY) + 60)
		{
			Check(string.Format("BTR to the base at +%1 s after the first shot", T(BTR_TO_BASE_DELAY)), false, string.Format("nothing after %1 s", Math.Round(elapsed)));
			NextStep(1);
			return;
		}

		RepeatStep(2);
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckBtrToBase()
	{
		Info("Random BTR orders: " + DescribeBtrOrders());
		CheckInt("Random BTRs sent to the base", CountBtrsWithWaypoint("WP_RdmBTR_BaseSAD"), 1);
		NextStep(1);
	}

	//------------------------------------------------------------------------------------------------
	//! Hull of the Mi-8 destroyed: PDP_HELI_LOST, then the fallback event (message, 2 BTRs blocking).
	protected void DestroyHeli()
	{
		IEntity heli = Find("Mi8MT_armed1");
		SCR_DamageManagerComponent damageManager;
		if (heli)
			damageManager = SCR_DamageManagerComponent.Cast(heli.FindComponent(SCR_DamageManagerComponent));

		if (damageManager && damageManager.GetDefaultHitZone())
			damageManager.GetDefaultHitZone().SetHealthScaled(0);
		else
			Check("Mi-8 hull can be destroyed by the test", false);

		NextStep(5);
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckFallback()
	{
		Check("Hull destroyed raises PDP_HELI_LOST", IsFlagSet("PDP_HELI_LOST"));
		Check("Fallback event sends the blocking BTRs", IsFlagSet("PDP_BTR_BLOCK"));
		Info("Random BTR orders: " + DescribeBtrOrders());
		CheckInt("Random BTR sent to block point 1", CountBtrsSentTo("WP_BlockBTR_1"), 1);
		CheckInt("Random BTR sent to block point 2", CountBtrsSentTo("WP_BlockBTR_2"), 1);
		CheckInt("Still one random BTR on the base", CountBtrsWithWaypoint("WP_RdmBTR_BaseSAD"), 1);
		Check("Half of the players not lost yet", !IsFlagSet("PDP_HALF_LOST"));
		NextStep(1);
	}

	//------------------------------------------------------------------------------------------------
	//! One of the two players dies: GDC_PlayersLostFlagEntity (every 5 s) must raise PDP_HALF_LOST.
	protected void KillPilot()
	{
		SCR_ChimeraCharacter pilot = SCR_ChimeraCharacter.Cast(m_Pilot);
		if (pilot && pilot.GetDamageManager())
		{
			pilot.GetDamageManager().EnableDamageHandling(true);
			pilot.GetDamageManager().SetHealthScaled(0);
		}

		NextStep(1);
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckHalfLost()
	{
		if (IsFlagSet("PDP_HALF_LOST"))
		{
			Check("One player dead of two raises PDP_HALF_LOST", true, string.Format("%1 s after the death", Math.Round(StepElapsed())));
			NextStep(1);
			return;
		}

		if (StepElapsed() > 20)
		{
			Check("One player dead of two raises PDP_HALF_LOST", false, string.Format("pilot alive %1, after 20 s", IsAlive(m_Pilot)));
			NextStep(1);
			return;
		}

		RepeatStep(1);
	}

	//------------------------------------------------------------------------------------------------
	protected void FinalReport()
	{
		Check("Ambient helicopter took off", m_fHeliMaxHeight > 40, string.Format("max %1 m above ground", Math.Round(m_fHeliMaxHeight)));
		// Shortened timers remove the helicopter before it can fly to its orbit: informative only
		if (GetTimeScale() < 1 && m_fHeliMinOrbitDistance >= 800)
			Info(string.Format("Ambient helicopter not at its orbit (shortened timers): closest %1 m from the orbit centre", Math.Round(m_fHeliMinOrbitDistance)));
		else
			Check("Ambient helicopter reached its orbit", m_fHeliMinOrbitDistance < 800, string.Format("closest %1 m from the orbit centre", Math.Round(m_fHeliMinOrbitDistance)));
		Info(string.Format("Maximum enemy AI: %1", m_iMaxAI));
		if (m_bAlertForced)
			Warn("The wake-up waves were tested with a forced alert");

		Finish();
	}

	//------------------------------------------------------------------------------------------------
	//! \return Number of random BTRs whose crew's current waypoint has this name
	protected static const float POST_REACHED_DISTANCE = 30;

	//------------------------------------------------------------------------------------------------
	//! \return Random BTRs with this current waypoint, or already within POST_REACHED_DISTANCE of it
	//! (a reached waypoint is completed and leaves the group)
	protected int CountBtrsSentTo(string waypointName)
	{
		IEntity waypoint = Find(waypointName);
		int count;
		for (int i = 1; i <= 6; i++)
		{
			IEntity btr = GetSlotEntity("PDP_RdmBTR" + i);
			AIGroup group = GetBtrCrewGroup(btr);
			if (group && group.GetCurrentWaypoint() && group.GetCurrentWaypoint().GetName() == waypointName)
				count++;
			else if (btr && waypoint && vector.DistanceXZ(btr.GetOrigin(), waypoint.GetOrigin()) <= POST_REACHED_DISTANCE)
				count++;
		}

		return count;
	}

	//------------------------------------------------------------------------------------------------
	protected int CountBtrsWithWaypoint(string waypointName)
	{
		int count;
		for (int i = 1; i <= 6; i++)
		{
			AIGroup group = GetBtrCrewGroup(GetSlotEntity("PDP_RdmBTR" + i));
			if (group && group.GetCurrentWaypoint() && group.GetCurrentWaypoint().GetName() == waypointName)
				count++;
		}

		return count;
	}

	//------------------------------------------------------------------------------------------------
	protected string DescribeBtrOrders()
	{
		string text;
		for (int i = 1; i <= 6; i++)
		{
			IEntity btr = GetSlotEntity("PDP_RdmBTR" + i);
			if (!btr)
				continue;

			string waypoint = "none";
			AIGroup group = GetBtrCrewGroup(btr);
			if (group && group.GetCurrentWaypoint())
				waypoint = group.GetCurrentWaypoint().GetName();

			text += string.Format("BTR%1 %2 at %3; ", i, waypoint, Pos(btr.GetOrigin()));
		}

		return text;
	}

	//------------------------------------------------------------------------------------------------
	//! \return AI group of a vehicle's living driver, null if none
	protected AIGroup GetBtrCrewGroup(IEntity vehicle)
	{
		if (!vehicle)
			return null;

		BaseCompartmentManagerComponent manager = BaseCompartmentManagerComponent.Cast(vehicle.FindComponent(BaseCompartmentManagerComponent));
		if (!manager)
			return null;

		array<BaseCompartmentSlot> slots = {};
		manager.GetCompartments(slots);
		foreach (BaseCompartmentSlot slot : slots)
		{
			if (slot.GetType() == ECompartmentType.PILOT && IsAlive(slot.GetOccupant()))
				return GetCharacterGroup(slot.GetOccupant());
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	protected void StartSampling()
	{
		if (m_bSampling)
			return;

		m_bSampling = true;
		GetGame().GetCallqueue().CallLater(Sample, SAMPLE_PERIOD * 1000, true);
	}

	//------------------------------------------------------------------------------------------------
	protected void Sample()
	{
		if (m_bDone)
		{
			GetGame().GetCallqueue().Remove(Sample);
			return;
		}

		array<IEntity> enemies = {};
		m_iMaxAI = Math.Max(m_iMaxAI, GetAICharacters(ENEMY_FACTION, enemies));

		IEntity heli = GetSlotEntity("PDP_HeliSlot");
		if (heli && !m_Heli)
		{
			m_Heli = heli;
			m_fHeliSpawnTime = Now();
			Info("Ambient helicopter spawned at " + Pos(heli.GetOrigin()));
		}

		if (m_Heli && m_fHeliDespawnTime < 0)
		{
			if (!heli)
			{
				m_fHeliDespawnTime = Now();
				Info("Ambient helicopter despawned");
				return;
			}

			vector position = heli.GetOrigin();
			m_fHeliMaxHeight = Math.Max(m_fHeliMaxHeight, position[1] - GetGame().GetWorld().GetSurfaceY(position[0], position[2]));
			m_fHeliMinOrbitDistance = Math.Min(m_fHeliMinOrbitDistance, vector.DistanceXZ(position, Vector(6936, 0, 4542)));
		}
	}

	// ----- Scenario Framework helpers -------------------------------------------------------------

	//------------------------------------------------------------------------------------------------
	//! \return Entity spawned by a Scenario Framework slot, null if not spawned (yet) or deleted
	protected IEntity GetSlotEntity(string slotName)
	{
		IEntity slot = Find(slotName);
		if (!slot)
			return null;

		SCR_ScenarioFrameworkLayerBase layer = SCR_ScenarioFrameworkLayerBase.Cast(slot.FindComponent(SCR_ScenarioFrameworkLayerBase));
		if (!layer)
			return null;

		return layer.GetSpawnedEntity();
	}

	//------------------------------------------------------------------------------------------------
	//! \return Group spawned by a SlotAI, whether the slot holds the group or one character
	protected SCR_AIGroup GetSlotGroup(string slotName)
	{
		IEntity spawned = GetSlotEntity(slotName);
		SCR_AIGroup group = SCR_AIGroup.Cast(spawned);
		if (group)
			return group;

		return GetCharacterGroup(spawned);
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckSlotGroup(string label, string slotName, int expected)
	{
		array<IEntity> members = {};
		CheckInt(label + " members", GetGroupMembers(GetSlotGroup(slotName), members), expected);
	}
}

//! Client part: what each client sees of the fog (replication of the server's fog override).
class GDC_MissionTestClient_PDP : GDC_MissionTest
{
	protected float m_fMaxFog = -1;
	protected float m_fLastFog = -1;
	protected bool m_bLastOverridden;
	protected float m_fFadeStart = -1;
	protected float m_fBiggestRise;

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "Puree de poix (client)";
	}

	//------------------------------------------------------------------------------------------------
	override protected void RunStep(int step)
	{
		ChimeraWorld world = GetGame().GetWorld();
		BaseWeatherManagerEntity weather = world.GetTimeAndWeatherManager();
		float fog = weather.GetFogAmount();

		// Without override the client reads 0: the first overridden sample is no rise
		bool overridden = weather.IsFogAmountOverridden();
		if (m_bLastOverridden && overridden && fog > m_fLastFog)
			m_fBiggestRise = Math.Max(m_fBiggestRise, fog - m_fLastFog);

		m_bLastOverridden = overridden;

		if (m_fFadeStart < 0 && m_fMaxFog >= 0.7 && fog < m_fMaxFog - 0.02)
		{
			m_fFadeStart = Now();
			Info(string.Format("Fog starts lifting: %1", fog));
		}

		m_fMaxFog = Math.Max(m_fMaxFog, fog);
		m_fLastFog = fog;

		if (Math.Mod(Math.Round(StepElapsed()), 30) < 5)
			Info(string.Format("Client fog %1 (override %2)", fog, weather.IsFogAmountOverridden()));

		if (m_fFadeStart >= 0 && fog <= 0.02)
		{
			Check("Client sees the Haze fog", m_fMaxFog >= 0.7, string.Format("max %1", m_fMaxFog));
			// The server test shortens the fade to 120 s
			Check("Client sees the fog lift progressively", Now() - m_fFadeStart > 100 && m_fBiggestRise <= 0.02, string.Format("%1 s, biggest rise %2", Math.Round(Now() - m_fFadeStart), m_fBiggestRise));
			Finish();
			return;
		}

		if (StepElapsed() > 3600)
		{
			Check("Client sees the fog lift", false, string.Format("fog %1 after 60 min, max %2", fog, m_fMaxFog));
			Finish();
			return;
		}

		RepeatStep(5);
	}
}
