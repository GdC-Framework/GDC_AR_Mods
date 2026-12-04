// GDC_MissionTest_Tilw.c
// Path in mod: Scripts/Game/GDC/MissionTests/Missions/GDC_MissionTest_Tilw.c

//! TILW features that wait for the game start (game mode state GAME), on their test world
//! (worlds/tanin69/_Tests/GDC_Tilw_AutoTest.ent, Arland), with either lobby (run_mission_test.ps1 -Lobby).
//! They depend on TILW_Lobby.GetOnGameStateChange(), whose lobby code is compiled out when TILW loads before the lobby.
//! Before the game: the pregame crew is in its vehicle, the other crew, the spawned prefab and the game start event
//! wait. The clock is then moved 3 h forward, as a long briefing would. At the game start: crew, prefab and event
//! are there, and TILW has put the clock back to its starting time.
//! GDC AR Lib's own game start recheck is switched off for this scenario (GDC_TILW_MissionTestHooks.c), so that the
//! game start event shows what TILW does by itself.
class GDC_MissionTest_Tilw : GDC_MissionTest
{
	static const string FLAG_GAME_START = "T_GAME_START_EVENT";
	static const string CREW_PREGAME = "T_CrewPregame";
	static const string CREW_GAME = "T_CrewGame";
	static const string SPAWNED = "T_SPAWNED";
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
			case 9: Finish(); return;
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

		NextStep(1);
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
