// GDC_MissionTest_WIC.c
// Path in mod: Scripts/Game/GDC/MissionTests/Missions/GDC_MissionTest_WIC.c

//! A FIA patrol around the main camp, followed during the whole test.
class GDC_WICPatrol
{
	string m_sName;
	ref array<string> m_aWaypoints = {};
	ref array<bool> m_aVisited = {};
	SCR_AIGroup m_Group;
	float m_fMinTyroneDistance = 1000000;
	float m_fContactStartDistance = -1;
	float m_fContactMinDistance = 1000000;
}

//! Automated test of the mission "Le maquis de Tyrone" (worlds/tanin69/_En cours/Le_maquis_de_Tyrone, Winter Everon).
//! Checks the FIA around the main camp: the AI census, then at rest the two patrols walk their loop, the reserve
//! stays grouped at the camp and the posts hold; then the first player shows himself in front of the west post and
//! fires at it in two bursts, and the test checks that the west patrol and the reserve come, and that the west
//! patrol stays away from Tyrone.
//! The players are invulnerable. While waiting they stay in the woods west of the camp: under 1 km from the
//! FIA watched (beyond, the AI LOD system switches them off), out of sight of the patrols and of the logistics base
//! (FIA_Base2).
class GDC_MissionTest_WIC : GDC_MissionTest
{
	protected const FactionKey ENEMY_FACTION = "FIA";
	protected const int EXPECTED_FIA = 114; // 96 on foot + 2 BRDM patrol crew + 16 added by the mission maker (not checked group by group)
	protected const float SAMPLE_PERIOD = 2;
	// A patrol has reached a waypoint when its leader comes this close
	protected const float WAYPOINT_REACHED = 15;
	protected const float REST_MAX_TIME = 600;
	protected const float CONTACT_TIME = 300;
	// The reserve has no waypoint: at rest it must stay grouped where it was placed
	protected const float RESERVE_MAX_SPREAD = 30;
	protected const float RESERVE_MAX_DRIFT = 30;
	protected const float POST_MAX_DRIFT = 30;
	protected const float CAMP_SQUAD_MAX_DRIFT = 60;
	// Shots are audible up to 500 m: the west patrol must not be drawn to Tyrone
	protected const float TYRONE_MIN_DISTANCE = 450;
	protected const float COME_CLOSER = 80;
	// Contact: the first player fires at the west post from FIRE_START to FIRE_END, then from REFIRE_START to REFIRE_END
	// (seconds after he was sent there): a group forgets a lost threat after 120 s
	protected const float FIRE_START = 10;
	protected const float FIRE_END = 40;
	protected const float REFIRE_START = 130;
	protected const float REFIRE_END = 160;

	// Woods west of the camp, about 400 m from the patrol loops and the west post, 430 m from the logistics base;
	// front of the west post, in the open
	protected const vector WAIT_SPOT = "4325 0 8450";
	protected const vector CONTACT_SPOT = "4620 0 8530";

	protected int m_iPlayer1;
	protected int m_iPlayer2;
	protected IEntity m_Slot1;
	protected IEntity m_Slot2;
	protected bool m_bSlotsApplied;
	protected float m_fLastAdvance = -1000;
	protected float m_fGameStartTime = -1;

	protected ref array<ref GDC_WICPatrol> m_aPatrols = {};
	protected SCR_AIGroup m_Reserve;
	protected vector m_vReserveStart;
	protected float m_fReserveMaxSpread;
	protected float m_fReserveMaxDrift;
	protected float m_fReserveContactStart = -1;
	protected float m_fReserveContactMin = 1000000;
	protected ref map<string, vector> m_mHolders = new map<string, vector>();
	protected ref map<string, float> m_mHolderDrift = new map<string, float>();
	protected bool m_bSampling;
	protected bool m_bContact;
	protected vector m_vPostW;
	protected bool m_bFiring;
	protected int m_iPostWShots;
	protected ref map<IEntity, int> m_mPostWAmmo = new map<IEntity, int>();
	protected int m_iReserveMaxTargets;
	protected bool m_bReserveKnewPlayer;
	protected ref array<string> m_aReserveStates = {};

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "Le maquis de Tyrone";
	}

	//------------------------------------------------------------------------------------------------
	override protected void RunStep(int step)
	{
		switch (step)
		{
			case 1: WaitForPlayers(); return;
			case 2: CheckLobby(); return;
			case 3: TakeSlots(); return;
			case 4: WaitForGame(); return;
			case 5: GoToWaitSpot(); return;
			case 6: CheckCensus(); return;
			case 7: WatchRest(); return;
			case 8: CheckRest(); return;
			case 9: WatchContact(); return;
			case 10: FinalReport(); return;
		}
	}

	// ----- Lobby ----------------------------------------------------------------------------------

	//------------------------------------------------------------------------------------------------
	protected void WaitForPlayers()
	{
		if (GetPlayerCount() >= 2 && GetGameState() != SCR_EGameModeState.NULL)
		{
			m_iPlayer1 = GetPlayerId(0);
			m_iPlayer2 = GetPlayerId(1);
			Info(string.Format("Players connected: %1 and %2", m_iPlayer1, m_iPlayer2));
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
		array<string> names = {
			"TILW_MF", "Trg_FIA_Loose_MainCamp", "FIA_Main_Base", "FIA_Base0",
			"Post_N", "Post_W", "Post_E", "Post_N_WP", "Post_W_WP", "Post_E_WP",
			"Pat_W", "Pat_W_WP1", "Pat_W_WP2", "Pat_W_WP3", "Pat_W_Cycle",
			"Pat_E", "Pat_E_WP1", "Pat_E_WP2", "Pat_E_WP3", "Pat_E_Cycle",
			"Reserve", "Grp_H", "Grp_H_WP",
			"Base2_Gate", "Base2_Guard", "Base2_Crew", "Base2_Gate_WP", "Base2_Guard_WP", "Base2_Crew_WP",
			"Base2_MG_W", "Base2_MG_N", "Base2_MG_W_Crew", "Base2_MG_N_Crew", "Base2_MG_W_WP", "Base2_MG_N_WP"
		};
		CheckEntitiesExist(names);
		Check("Mission flag not set before the game", !IsFlagSet("FIA_LOOSE_MAIN_CAMP"));

		// The playable group of the mission has no name: take the first two RL slots
		PS_PlayableManager manager = PS_PlayableManager.GetInstance();
		map<RplId, ref PS_PlayableContainer> playables = manager.GetPlayables();
		Info(string.Format("Playable slots: %1", playables.Count()));
		foreach (RplId id, PS_PlayableContainer container : playables)
		{
			if (!container || !container.GetPlayableComponent())
				continue;

			IEntity character = container.GetPlayableComponent().GetOwner();
			if (!m_Slot1)
				m_Slot1 = character;
			else if (!m_Slot2)
				m_Slot2 = character;
		}

		Check("Two playable slots found", m_Slot1 && m_Slot2);

		if (GetGameState() == SCR_EGameModeState.PREGAME)
			AdvanceLobby();

		NextStep(3);
	}

	//------------------------------------------------------------------------------------------------
	protected void TakeSlots()
	{
		Check("First slot taken by the first player", AssignSlot(m_iPlayer1, m_Slot1));
		Check("Second slot taken by the second player", AssignSlot(m_iPlayer2, m_Slot2));
		NextStep(5);
	}

	//------------------------------------------------------------------------------------------------
	//! Advances the lobby until the game runs and both players control their slot.
	protected void WaitForGame()
	{
		bool ready1 = GetPlayerEntity(m_iPlayer1) == m_Slot1;
		bool ready2 = GetPlayerEntity(m_iPlayer2) == m_Slot2;
		if (ready1 && ready2 && GetGameState() == SCR_EGameModeState.GAME)
		{
			Check("Players control their slot", true, string.Format("%1 s", Math.Round(StepElapsed())));
			m_fGameStartTime = Now();
			SetInvulnerable(m_Slot1);
			SetInvulnerable(m_Slot2);
			NextStep(1);
			return;
		}

		if (GetGameState() != SCR_EGameModeState.GAME && Now() - m_fLastAdvance > 8)
		{
			m_fLastAdvance = Now();
			AdvanceLobby();
		}

		if (StepElapsed() > 40 && !m_bSlotsApplied)
		{
			m_bSlotsApplied = true;
			PS_PlayableManager.GetInstance().ApplyPlayable(m_iPlayer1);
			PS_PlayableManager.GetInstance().ApplyPlayable(m_iPlayer2);
			Warn("Slots applied by the server, the clients did not take them");
		}

		if (StepElapsed() > 120)
		{
			Check("Players control their slot", false, string.Format("player 1 %1, player 2 %2, state %3", ready1, ready2, typename.EnumToString(SCR_EGameModeState, GetGameState())));
			Finish();
			return;
		}

		RepeatStep(1);
	}

	//------------------------------------------------------------------------------------------------
	protected void GoToWaitSpot()
	{
		MoveTo(m_iPlayer1, GroundPosition(WAIT_SPOT[0] - 2, WAIT_SPOT[2]));
		MoveTo(m_iPlayer2, GroundPosition(WAIT_SPOT[0] + 2, WAIT_SPOT[2]));
		// Leaves time to the spawn queue to fill the groups, and to the AI near the players to wake up
		NextStep(30);
	}

	// ----- Census ---------------------------------------------------------------------------------

	//------------------------------------------------------------------------------------------------
	protected void CheckCensus()
	{
		vector player = GetPlayerEntity(m_iPlayer1).GetOrigin();
		Check("Players in the woods west of the camp", vector.DistanceXZ(player, WAIT_SPOT) < 20, Pos(player));

		array<IEntity> fia = {};
		CheckInt("FIA AI at the start", GetAICharacters(ENEMY_FACTION, fia), EXPECTED_FIA);

		CheckGroupSize("Post_N", 2);
		CheckGroupSize("Post_W", 2);
		CheckGroupSize("Post_E", 2);
		CheckGroupSize("Pat_W", 5);
		CheckGroupSize("Pat_E", 5);
		CheckGroupSize("Reserve", 7);
		CheckGroupSize("Grp_H", 7);
		CheckGroupSize("Base2_Gate", 2);
		CheckGroupSize("Base2_Guard", 5);
		CheckGroupSize("Base2_Crew", 2);
		CheckGroupSize("Base2_MG_W_Crew", 2);
		CheckGroupSize("Base2_MG_N_Crew", 2);

		AddPatrol("Pat_W");
		AddPatrol("Pat_E");

		m_Reserve = SCR_AIGroup.Cast(Find("Reserve"));
		GetGroupPosition(m_Reserve, m_vReserveStart);
		m_vPostW = Find("Post_W_WP").GetOrigin();

		AddHolder("Post_N", "Post_N_WP");
		AddHolder("Post_W", "Post_W_WP");
		AddHolder("Post_E", "Post_E_WP");
		AddHolder("Grp_H", "Grp_H_WP");
		AddHolder("Base2_Gate", "Base2_Gate_WP");
		AddHolder("Base2_Guard", "Base2_Guard_WP");
		AddHolder("Base2_Crew", "Base2_Crew_WP");
		AddHolder("Base2_MG_W_Crew", "Base2_MG_W_WP");
		AddHolder("Base2_MG_N_Crew", "Base2_MG_N_WP");

		m_bSampling = true;
		GetGame().GetCallqueue().CallLater(Sample, SAMPLE_PERIOD * 1000, true);
		NextStep(1);
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckGroupSize(string groupName, int expected)
	{
		array<IEntity> members = {};
		CheckInt(groupName + " members", GetGroupMembers(SCR_AIGroup.Cast(Find(groupName)), members), expected);
	}

	//------------------------------------------------------------------------------------------------
	protected void AddPatrol(string groupName)
	{
		GDC_WICPatrol patrol = new GDC_WICPatrol();
		patrol.m_sName = groupName;
		patrol.m_Group = SCR_AIGroup.Cast(Find(groupName));
		for (int i = 1; i <= 3; i++)
		{
			patrol.m_aWaypoints.Insert(string.Format("%1_WP%2", groupName, i));
			patrol.m_aVisited.Insert(false);
		}

		m_aPatrols.Insert(patrol);
	}

	//------------------------------------------------------------------------------------------------
	//! A group with a Defend waypoint that must hold its place: drift measured from its waypoint.
	protected void AddHolder(string groupName, string waypointName)
	{
		m_mHolders.Insert(groupName, Find(waypointName).GetOrigin());
		m_mHolderDrift.Insert(groupName, 0);
	}

	// ----- Sampling -------------------------------------------------------------------------------

	//------------------------------------------------------------------------------------------------
	protected void Sample()
	{
		if (!m_bSampling)
			return;

		IEntity tyrone = Find("FIA_Base0");
		foreach (GDC_WICPatrol patrol : m_aPatrols)
		{
			vector position;
			if (!GetGroupPosition(patrol.m_Group, position))
				continue;

			foreach (int i, string waypointName : patrol.m_aWaypoints)
			{
				IEntity waypoint = Find(waypointName);
				if (waypoint && vector.DistanceXZ(position, waypoint.GetOrigin()) < WAYPOINT_REACHED)
					patrol.m_aVisited[i] = true;
			}

			if (tyrone)
				patrol.m_fMinTyroneDistance = Math.Min(patrol.m_fMinTyroneDistance, vector.DistanceXZ(position, tyrone.GetOrigin()));

			if (m_bContact)
				patrol.m_fContactMinDistance = Math.Min(patrol.m_fContactMinDistance, vector.DistanceXZ(position, m_vPostW));
		}

		vector reservePosition;
		if (GetGroupPosition(m_Reserve, reservePosition))
		{
			if (m_bContact)
			{
				m_fReserveContactMin = Math.Min(m_fReserveContactMin, vector.DistanceXZ(reservePosition, m_vPostW));
				SampleReserveKnowledge();
			}
			else
			{
				m_fReserveMaxDrift = Math.Max(m_fReserveMaxDrift, vector.DistanceXZ(reservePosition, m_vReserveStart));
				m_fReserveMaxSpread = Math.Max(m_fReserveMaxSpread, GetSpread(m_Reserve));
			}
		}

		if (m_bContact)
			SamplePostWShots();

		if (!m_bContact)
		{
			foreach (string groupName, vector origin : m_mHolders)
			{
				vector holderPosition;
				if (GetGroupPosition(SCR_AIGroup.Cast(Find(groupName)), holderPosition))
					m_mHolderDrift.Set(groupName, Math.Max(m_mHolderDrift.Get(groupName), vector.DistanceXZ(holderPosition, origin)));
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Counts the shots of the west post from the ammo of its members' current muzzles (the server owns the AI).
	protected void SamplePostWShots()
	{
		array<IEntity> members = {};
		GetGroupMembers(SCR_AIGroup.Cast(Find("Post_W")), members);
		foreach (IEntity member : members)
		{
			int ammo = GetMuzzleAmmo(member);
			if (ammo < 0)
				continue;

			if (m_mPostWAmmo.Contains(member) && m_mPostWAmmo.Get(member) > ammo)
				m_iPostWShots += m_mPostWAmmo.Get(member) - ammo;

			m_mPostWAmmo.Set(member, ammo);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! \return Ammo in the current muzzle of a character, -1 without a weapon
	protected int GetMuzzleAmmo(IEntity character)
	{
		CharacterControllerComponent controller = CharacterControllerComponent.Cast(character.FindComponent(CharacterControllerComponent));
		if (!controller || !controller.GetWeaponManagerComponent())
			return -1;

		BaseWeaponComponent weapon = controller.GetWeaponManagerComponent().GetCurrentWeapon();
		if (!weapon)
			return -1;

		BaseMuzzleComponent muzzle = weapon.GetCurrentMuzzle();
		if (!muzzle)
			return -1;

		return muzzle.GetAmmoCount();
	}

	//------------------------------------------------------------------------------------------------
	//! Records what the reserve knows: number of threats, whether player 1 is one of them, threat states seen.
	protected void SampleReserveKnowledge()
	{
		SCR_AIGroupUtilityComponent utility = SCR_AIGroupUtilityComponent.Cast(m_Reserve.FindComponent(SCR_AIGroupUtilityComponent));
		if (!utility || !utility.m_Perception)
			return;

		SCR_AIGroupPerception perception = utility.m_Perception;
		m_iReserveMaxTargets = Math.Max(m_iReserveMaxTargets, perception.m_aTargets.Count());

		IEntity player = GetGame().GetPlayerManager().GetPlayerControlledEntity(m_iPlayer1);
		if (player && perception.m_aTargetEntities.Contains(player))
			m_bReserveKnewPlayer = true;

		foreach (SCR_AIGroupTargetCluster cluster : perception.m_aTargetClusters)
		{
			if (!cluster.m_State)
				continue;

			string state = typename.EnumToString(EAITargetClusterState, cluster.m_State.m_eState);
			if (!m_aReserveStates.Contains(state))
				m_aReserveStates.Insert(state);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! \return Largest distance of a living member from the group's centre
	protected float GetSpread(SCR_AIGroup group)
	{
		array<IEntity> members = {};
		if (GetGroupMembers(group, members) == 0)
			return 0;

		vector centre;
		foreach (IEntity member : members)
		{
			centre += member.GetOrigin();
		}

		centre = centre * (1.0 / members.Count());
		float spread;
		foreach (IEntity member : members)
		{
			spread = Math.Max(spread, vector.DistanceXZ(member.GetOrigin(), centre));
		}

		return spread;
	}

	// ----- At rest --------------------------------------------------------------------------------

	//------------------------------------------------------------------------------------------------
	//! Waits until both patrols have walked their three waypoints.
	protected void WatchRest()
	{
		bool allVisited = true;
		foreach (GDC_WICPatrol patrol : m_aPatrols)
		{
			if (patrol.m_aVisited.Find(false) != -1)
				allVisited = false;
		}

		if (allVisited || StepElapsed() > REST_MAX_TIME)
		{
			Info(string.Format("Rest phase: %1 s", Math.Round(StepElapsed())));
			NextStep(1);
			return;
		}

		RepeatStep(5);
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckRest()
	{
		foreach (GDC_WICPatrol patrol : m_aPatrols)
		{
			array<string> missed = {};
			foreach (int i, string waypointName : patrol.m_aWaypoints)
			{
				if (!patrol.m_aVisited[i])
					missed.Insert(waypointName);
			}

			Check(patrol.m_sName + " walked its three waypoints", missed.IsEmpty(), "missed: " + JoinStrings(missed));
		}

		Check("Reserve stayed grouped", m_fReserveMaxSpread < RESERVE_MAX_SPREAD, string.Format("spread up to %1 m", Math.Round(m_fReserveMaxSpread)));
		Check("Reserve stayed where it was placed", m_fReserveMaxDrift < RESERVE_MAX_DRIFT, string.Format("drift up to %1 m", Math.Round(m_fReserveMaxDrift)));

		foreach (string groupName, float drift : m_mHolderDrift)
		{
			float limit = POST_MAX_DRIFT;
			if (groupName == "Grp_H" || groupName == "Base2_Guard")
				limit = CAMP_SQUAD_MAX_DRIFT;

			Check(groupName + " held its place", drift < limit, string.Format("up to %1 m from its waypoint", Math.Round(drift)));
		}

		// Contact: the first player shows himself in front of the west post
		foreach (GDC_WICPatrol watched : m_aPatrols)
		{
			vector patrolPosition;
			if (GetGroupPosition(watched.m_Group, patrolPosition))
				watched.m_fContactStartDistance = vector.DistanceXZ(patrolPosition, m_vPostW);
		}

		vector reservePosition;
		if (GetGroupPosition(m_Reserve, reservePosition))
			m_fReserveContactStart = vector.DistanceXZ(reservePosition, m_vPostW);

		MoveTo(m_iPlayer1, GroundPosition(CONTACT_SPOT[0], CONTACT_SPOT[2]));
		m_bContact = true;
		Info(string.Format("Contact: player 1 sent %1 m from the west post", Math.Round(vector.DistanceXZ(CONTACT_SPOT, m_vPostW))));
		NextStep(1);
	}

	// ----- Contact --------------------------------------------------------------------------------

	//------------------------------------------------------------------------------------------------
	protected void WatchContact()
	{
		float elapsed = StepElapsed();
		bool fire = (elapsed >= FIRE_START && elapsed < FIRE_END) || (elapsed >= REFIRE_START && elapsed < REFIRE_END);
		if (fire != m_bFiring)
		{
			SCR_PlayerController controller = SCR_PlayerController.Cast(GetGame().GetPlayerManager().GetPlayerController(m_iPlayer1));
			if (controller)
				controller.GDC_TestFire(m_vPostW, fire);

			m_bFiring = fire;
			string verb = "stops";
			if (fire)
				verb = "starts";

			Info(string.Format("Player 1 %1 firing at the west post (%2 s)", verb, Math.Round(elapsed)));
		}

		if (elapsed < CONTACT_TIME)
		{
			RepeatStep(1);
			return;
		}

		SCR_PlayerController shooter = SCR_PlayerController.Cast(GetGame().GetPlayerManager().GetPlayerController(m_iPlayer1));
		int shots;
		if (shooter)
			shots = shooter.GDC_GetTestShots();

		Check("Player 1 fired at the west post", shots > 0, string.Format("%1 shot(s)", shots));
		Info(string.Format("West post fired %1 shot(s)", m_iPostWShots));
		Info(string.Format("Reserve knew up to %1 threat(s), player 1 among them: %2, threat states: %3", m_iReserveMaxTargets, m_bReserveKnewPlayer, JoinStrings(m_aReserveStates)));

		SCR_AIGroup postW = SCR_AIGroup.Cast(Find("Post_W"));
		SCR_AIGroupUtilityComponent utility;
		if (postW)
			utility = SCR_AIGroupUtilityComponent.Cast(postW.FindComponent(SCR_AIGroupUtilityComponent));

		if (utility && utility.m_Perception)
			Info(string.Format("West post knows %1 target(s)", utility.m_Perception.m_aTargets.Count()));

		foreach (GDC_WICPatrol patrol : m_aPatrols)
		{
			string detail = string.Format("%1 m from the west post at contact, closest %2 m", Math.Round(patrol.m_fContactStartDistance), Math.Round(patrol.m_fContactMinDistance));
			if (patrol.m_sName == "Pat_W")
				Check("Pat_W came to the west post", patrol.m_fContactStartDistance - patrol.m_fContactMinDistance > COME_CLOSER || patrol.m_fContactMinDistance < COME_CLOSER, detail);
			else
				Info(patrol.m_sName + ": " + detail);
		}

		Check("Reserve came to the west post", m_fReserveContactStart - m_fReserveContactMin > COME_CLOSER, string.Format("%1 m from the west post at contact, closest %2 m", Math.Round(m_fReserveContactStart), Math.Round(m_fReserveContactMin)));
		NextStep(1);
	}

	//------------------------------------------------------------------------------------------------
	protected void FinalReport()
	{
		m_bSampling = false;
		GetGame().GetCallqueue().Remove(Sample);

		foreach (GDC_WICPatrol patrol : m_aPatrols)
		{
			string detail = string.Format("closest %1 m", Math.Round(patrol.m_fMinTyroneDistance));
			if (patrol.m_sName == "Pat_W")
				Check("Pat_W stayed away from Tyrone", patrol.m_fMinTyroneDistance > TYRONE_MIN_DISTANCE, detail);
			else
				Info(patrol.m_sName + " from Tyrone: " + detail);
		}

		array<IEntity> fia = {};
		Info(string.Format("FIA AI alive at the end: %1", GetAICharacters(ENEMY_FACTION, fia)));
		Info(string.Format("Test time since the game start: %1 s", Math.Round(Now() - m_fGameStartTime)));
		Finish();
	}

	//------------------------------------------------------------------------------------------------
	protected void MoveTo(int playerId, vector position)
	{
		SCR_PlayerController controller = SCR_PlayerController.Cast(GetGame().GetPlayerManager().GetPlayerController(playerId));
		if (controller)
			controller.GDC_TestMove(position);
	}
}
