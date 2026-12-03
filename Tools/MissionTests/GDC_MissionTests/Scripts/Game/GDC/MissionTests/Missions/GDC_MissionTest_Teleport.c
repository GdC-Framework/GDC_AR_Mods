// GDC_MissionTest_Teleport.c
// Path in mod: Scripts/Game/GDC/MissionTests/Missions/GDC_MissionTest_Teleport.c

//! Teleport modules of GDC AR Lib, on their test world (worlds/tanin69/_Tests/GDC_Teleport_AutoTest.ent), with either
//! lobby (run_mission_test.ps1 -Lobby). The checks themselves are GDC AR Lib's: its GDC_TeleportTestEntity runs them
//! with the tag [GDC_TeleportTest], on the first player's client (requests, rank, distance, destinations, clock),
//! on the second one's (group teleport takes him along, individual one doesn't) and on the server (no line drawn).
//! This scenario only takes the lobby slots, starts the game, and waits until the first player has reached the
//! last destination, Dest_Ind, plus the time the second player needs to finish.
class GDC_MissionTest_Teleport : GDC_MissionTest
{
	//! The second player checks for TRAVEL_WAIT * 5 s (20 s) that he stays behind: some margin on top
	static const float WATCHER_MARGIN = 30;
	//! Arrival tolerance of GDC_TeleportTestEntity
	static const float ARRIVAL_TOLERANCE = 10;

	protected int m_iFirstId;
	protected int m_iSecondId;
	protected ref array<IEntity> m_aSoldiers = {};

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "Teleport";
	}

	//------------------------------------------------------------------------------------------------
	override protected void RunStep(int step)
	{
		switch (step)
		{
			case 1: WaitForPlayers(); return;
			case 2: AdvanceLobby(); NextStep(3); return;
			case 3: TakeSlots(); return;
			case 4: AdvanceLobby(); NextStep(5); return;
			case 5: AdvanceLobby(); NextStep(3); return;
			case 6: WaitForControl(); return;
			case 7: WaitForLastDestination(); return;
			case 8: Finish(); return;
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
	protected void WaitForControl()
	{
		if (GetPlayerEntity(m_iFirstId) == m_aSoldiers[0] && GetPlayerEntity(m_iSecondId) == m_aSoldiers[1])
		{
			Check("Players control their slot", true, string.Format("%1 s", Math.Round(StepElapsed())));
			SetInvulnerable(m_aSoldiers[0]);
			SetInvulnerable(m_aSoldiers[1]);
			NextStep(5);
			return;
		}

		if (StepElapsed() > 90)
		{
			Check("Players control their slot", false, typename.EnumToString(SCR_EGameModeState, GetGameState()));
			Finish();
			return;
		}

		RepeatStep(1);
	}

	//------------------------------------------------------------------------------------------------
	protected void WaitForLastDestination()
	{
		IEntity destination = GetGame().GetWorld().FindEntityByName("Dest_Ind");
		if (!destination)
		{
			Check("Destination Dest_Ind found", false);
			Finish();
			return;
		}

		IEntity first = GetPlayerEntity(m_iFirstId);
		if (first && vector.Distance(first.GetOrigin(), destination.GetOrigin()) <= ARRIVAL_TOLERANCE)
		{
			Info(string.Format("First player at Dest_Ind after %1 s; results in the client and server logs", Math.Round(StepElapsed())));
			NextStep(WATCHER_MARGIN);
			return;
		}

		if (StepElapsed() > 300)
		{
			Check("First player reaches Dest_Ind", false, "not there after 300 s");
			Finish();
			return;
		}

		RepeatStep(1);
	}
}
