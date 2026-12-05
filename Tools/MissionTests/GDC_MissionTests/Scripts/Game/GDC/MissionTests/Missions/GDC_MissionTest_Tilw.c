// GDC_MissionTest_Tilw.c
// Path in mod: Scripts/Game/GDC/MissionTests/Missions/GDC_MissionTest_Tilw.c

//! TILW features that wait for the game start (game mode state GAME), on their test world
//! (worlds/tanin69/_Tests/GDC_Tilw_AutoTest.ent, Arland), with either lobby (run_mission_test.ps1 -Lobby).
//! They depend on TILW_Lobby.GetOnGameStateChange(), whose lobby code is compiled out when TILW loads before the lobby
//! and under the original Reforger Lobby: GDC AR Lib replaces it with a fallback on the base game mode (GDC_TILW_Lobby.c).
//! Before the game: the pregame crew is in its vehicle, the other crew, the spawned prefab and the game start event
//! wait. The clock is then moved 3 h forward, as a long briefing would. At the game start: crew, prefab and event
//! are there, and TILW has put the clock back to its starting time.
//! Then TILW's own lobby code (compiled with PS_LOBBY, defined by GDC RL Fixes under the original lobby): faction
//! tickets, and the respawn of a dead player when a TILW event gives a ticket (TILW_EditRespawnTicketsInstruction).
class GDC_MissionTest_Tilw : GDC_MissionTest
{
	static const string FLAG_GAME_START = "T_GAME_START_EVENT";
	static const string CREW_PREGAME = "T_CrewPregame";
	static const string CREW_GAME = "T_CrewGame";
	static const string SPAWNED = "T_SPAWNED";
	static const string FLAG_RESPAWN = "T_RESPAWN";
	static const string FACTION = "USSR";
	//! Clock shift during the briefing, in minutes
	static const int CLOCK_SHIFT = 180;
	//! Accepted difference between the clock at the game start and its starting time, in minutes
	static const int CLOCK_TOLERANCE = 15;

	protected int m_iFirstId;
	protected int m_iSecondId;
	protected ref array<IEntity> m_aSoldiers = {};
	protected int m_iStartMinutes = -1;

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "Tilw";
	}

	//------------------------------------------------------------------------------------------------
	override protected void RunStep(int step)
	{
		switch (step)
		{
			case 1: WaitForPlayers(); return;
			case 2: AdvanceLobby(); NextStep(3); return;
			case 3: TakeSlots(); return;
			case 4: CheckBeforeGame(); return;
			case 5: AdvanceLobby(); NextStep(5); return;
			case 6: AdvanceLobby(); NextStep(1); return;
			case 7: WaitForGame(); return;
			case 8: CheckAtGame(); return;
			case 9: CheckTickets(); return;
			case 10: WaitForSpectator(); return;
			case 11: WaitForRespawn(); return;
			case 12: Finish(); return;
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void WaitForPlayers()
	{
		if (GetPlayerCount() >= 2 && GetGameState() != SCR_EGameModeState.NULL)
		{
			m_iFirstId = GetPlayerId(0);
			m_iSecondId = GetPlayerId(1);
			Info(string.Format("Players connected: first %1, second %2", m_iFirstId, m_iSecondId));
			NextStep(5);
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
	//! The two players take the first two soldiers of the playable group
	protected void TakeSlots()
	{
		PS_PlayableManager manager = PS_PlayableManager.GetInstance();
		map<RplId, ref PS_PlayableContainer> playables = manager.GetPlayables();
		foreach (RplId id, PS_PlayableContainer container : playables)
		{
			if (container && container.GetPlayableComponent())
				m_aSoldiers.Insert(container.GetPlayableComponent().GetOwner());
		}

		if (!Check("At least 2 playable slots", m_aSoldiers.Count() >= 2, string.Format("%1", m_aSoldiers.Count())))
		{
			Finish();
			return;
		}

		Check("First player takes slot 0", AssignSlot(m_iFirstId, m_aSoldiers[0]));
		Check("Second player takes slot 1", AssignSlot(m_iSecondId, m_aSoldiers[1]));
		NextStep(3);
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckBeforeGame()
	{
		SCR_EGameModeState state = GetGameState();
		if (!Check("Still before the game", state != SCR_EGameModeState.GAME, typename.EnumToString(SCR_EGameModeState, state)))
		{
			Finish();
			return;
		}

		Check("Pregame crew in its vehicle before the game", GetCrewCount(Find(CREW_PREGAME)) > 0, CrewDetail(CREW_PREGAME));
		Check("Game crew not yet in its vehicle", GetCrewCount(Find(CREW_GAME)) == 0, CrewDetail(CREW_GAME));
		Check("Spawner (no pregame) waits for the game", !Find(SPAWNED));
		Check("Game start event waits for the game", !IsFlagSet(FLAG_GAME_START));

		// A long briefing: the clock moves on, TILW must put it back at the game start
		TimeAndWeatherManagerEntity manager = GetTimeManager();
		if (!Check("Time and weather manager found", manager != null))
		{
			Finish();
			return;
		}

		m_iStartMinutes = GetClockMinutes(manager);
		int shifted = (m_iStartMinutes + CLOCK_SHIFT) % 1440;
		manager.SetHoursMinutesSeconds(shifted / 60, shifted % 60, 0);
		Info(string.Format("Clock %1 moved to %2 during the briefing", ClockText(m_iStartMinutes), ClockText(GetClockMinutes(manager))));
		NextStep(1);
	}

	//------------------------------------------------------------------------------------------------
	protected void WaitForGame()
	{
		if (GetGameState() == SCR_EGameModeState.GAME)
		{
			Info(string.Format("Game started after %1 s", Math.Round(StepElapsed())));
			// The crew is spawned one seat per frame, the prefab after the state change, the conditions 10 ms later
			NextStep(10);
			return;
		}

		if (StepElapsed() > 90)
		{
			Check("Game started", false, typename.EnumToString(SCR_EGameModeState, GetGameState()));
			Finish();
			return;
		}

		RepeatStep(1);
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckAtGame()
	{
		Check("Pregame crew still in its vehicle", GetCrewCount(Find(CREW_PREGAME)) > 0, CrewDetail(CREW_PREGAME));
		Check("Game crew in its vehicle at the game start", GetCrewCount(Find(CREW_GAME)) > 0, CrewDetail(CREW_GAME));
		Check("Spawner (no pregame) spawned at the game start", Find(SPAWNED) != null);
		Check("Game start event ran (conditions rechecked at the game start)", IsFlagSet(FLAG_GAME_START));

		TimeAndWeatherManagerEntity manager = GetTimeManager();
		int now = GetClockMinutes(manager);
		int difference = Math.AbsInt(now - m_iStartMinutes);
		difference = Math.Min(difference, 1440 - difference);
		Check("Clock back to its starting time at the game start", difference <= CLOCK_TOLERANCE,
			string.Format("start %1, now %2", ClockText(m_iStartMinutes), ClockText(now)));

		// Past RL's hard freeze before killing anyone
		NextStep(15);
	}

	//------------------------------------------------------------------------------------------------
	//! TILW's own lobby code (tickets, respawn...) is compiled only with PS_LOBBY: under the original Reforger Lobby,
	//! GDC RL Fixes defines it. Then the second player dies with no ticket left.
	protected void CheckTickets()
	{
		if (!Check("TILW lobby code compiled (PS_LOBBY)", ClassExists("TILW_PS_OtherGameMode")))
		{
			Finish();
			return;
		}

		// The faction is declared in the game mode (Faction Respawn Count): TILW only keeps tickets for such factions
		TILW_Lobby.SetFactionTickets(FACTION, 3);
		int tickets = TILW_Lobby.GetFactionTickets(FACTION);
		TILW_Lobby.SetFactionTickets(FACTION, 0);
		Check("Faction tickets written and read back", tickets == 3, string.Format("%1", tickets));
		Check("Faction tickets back to 0", TILW_Lobby.GetFactionTickets(FACTION) == 0, string.Format("%1", TILW_Lobby.GetFactionTickets(FACTION)));

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(m_aSoldiers[1]);
		SCR_CharacterDamageManagerComponent damageManager = SCR_CharacterDamageManagerComponent.Cast(character.GetDamageManager());
		damageManager.Kill(Instigator.CreateInstigator(null));
		Info("Second player killed, no ticket left");
		NextStep(5);
	}

	//------------------------------------------------------------------------------------------------
	//! With no ticket, the lobby sends the dead player to spectator: then the TILW event gives a ticket and respawns
	protected void WaitForSpectator()
	{
		Check("Second player dead", !IsAlive(m_aSoldiers[1]));
		Check("Second player without a living slot character", !IsLivingSlotCharacter(GetPlayerEntity(m_iSecondId)), EntityText(GetPlayerEntity(m_iSecondId)));

		TILW_MissionFrameworkEntity framework = TILW_MissionFrameworkEntity.GetInstance();
		framework.AdjustMissionFlag(FLAG_RESPAWN, true);
		Info("Flag " + FLAG_RESPAWN + " set: TILW gives 1 ticket and respawns the dead");
		NextStep(1);
	}

	//------------------------------------------------------------------------------------------------
	protected void WaitForRespawn()
	{
		IEntity entity = GetPlayerEntity(m_iSecondId);
		bool respawned = IsLivingSlotCharacter(entity) && entity != m_aSoldiers[1];
		if (!respawned && StepElapsed() < 30)
		{
			RepeatStep(1);
			return;
		}

		Check("Second player respawned by TILW", respawned, string.Format("%1 after %2 s", EntityText(entity), Math.Round(StepElapsed())));
		Check("Ticket used by the respawn", TILW_Lobby.GetFactionTickets(FACTION) == 0, string.Format("%1", TILW_Lobby.GetFactionTickets(FACTION)));
		NextStep(1);
	}

	//------------------------------------------------------------------------------------------------
	//! \return True for a living playable character (a lobby slot), false for a corpse or a spectator body
	static bool IsLivingSlotCharacter(IEntity entity)
	{
		return entity && IsAlive(entity) && entity.FindComponent(PS_PlayableComponent) != null;
	}

	//------------------------------------------------------------------------------------------------
	static bool ClassExists(string className)
	{
		typename type = className.ToType();
		if (type)
			return true;

		return false;
	}

	//------------------------------------------------------------------------------------------------
	static string EntityText(IEntity entity)
	{
		if (!entity)
			return "no entity";

		string prefab;
		if (entity.GetPrefabData())
			prefab = FilePath.StripPath(entity.GetPrefabData().GetPrefabName());

		return string.Format("%1, alive %2, slot %3", prefab, IsAlive(entity), entity.FindComponent(PS_PlayableComponent) != null);
	}

	//------------------------------------------------------------------------------------------------
	//! \return Number of living characters in a vehicle
	static int GetCrewCount(IEntity vehicle)
	{
		if (!vehicle)
			return 0;

		BaseCompartmentManagerComponent manager = BaseCompartmentManagerComponent.Cast(vehicle.FindComponent(BaseCompartmentManagerComponent));
		if (!manager)
			return 0;

		int crew;
		array<BaseCompartmentSlot> slots = {};
		manager.GetCompartments(slots);
		foreach (BaseCompartmentSlot slot : slots)
		{
			if (IsAlive(slot.GetOccupant()))
				crew++;
		}

		return crew;
	}

	//------------------------------------------------------------------------------------------------
	static string CrewDetail(string vehicleName)
	{
		IEntity vehicle = Find(vehicleName);
		if (!vehicle)
			return vehicleName + " not found";

		return string.Format("%1: %2 aboard", vehicleName, GetCrewCount(vehicle));
	}

	//------------------------------------------------------------------------------------------------
	static TimeAndWeatherManagerEntity GetTimeManager()
	{
		ChimeraWorld world = ChimeraWorld.CastFrom(GetGame().GetWorld());
		if (!world)
			return null;

		return world.GetTimeAndWeatherManager();
	}

	//------------------------------------------------------------------------------------------------
	//! \return Time of day in minutes
	static int GetClockMinutes(TimeAndWeatherManagerEntity manager)
	{
		if (!manager)
			return -1;

		int hours, minutes, seconds;
		manager.GetHoursMinutesSeconds(hours, minutes, seconds);
		return hours * 60 + minutes;
	}

	//------------------------------------------------------------------------------------------------
	static string ClockText(int minutes)
	{
		if (minutes < 0)
			return "?";

		return string.Format("%1:%2", minutes / 60, (minutes % 60).ToString(2));
	}
}
