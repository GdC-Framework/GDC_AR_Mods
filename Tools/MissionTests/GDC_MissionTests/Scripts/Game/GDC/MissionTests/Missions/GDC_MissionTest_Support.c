// GDC_MissionTest_Support.c
// Path in mod: Scripts/Game/GDC/MissionTests/Missions/GDC_MissionTest_Support.c

//! Fire support module of GDC AR Lib, on its test world (worlds/tanin69/_Tests/GDC_Support_AutoTest.ent), with either
//! lobby (run_mission_test.ps1 -Lobby). The checks themselves are GDC AR Lib's: its GDC_SupportTestEntity runs them on
//! the first player's client once he controls a character, and logs them with the tag [GDC_SupportTest] (map
//! markers by faction, limits, access, range, missions and cooldowns). This scenario only takes the lobby slots,
//! starts the game, and waits until the test has used the last mission of the module T_Sequence.
class GDC_MissionTest_Support : GDC_MissionTest
{
	protected int m_iFirstId;
	protected int m_iSecondId;
	protected ref array<IEntity> m_aSoldiers = {};
	protected bool m_bMissionsSeen;

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "Fire support";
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
			case 7: WaitForClientTest(); return;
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
	//! The client test ends by using up the missions of T_Sequence, then checks for 10 s that none is left
	protected void WaitForClientTest()
	{
		GDC_SupportModuleComponent sequence;
		IEntity entity = GetGame().GetWorld().FindEntityByName("T_Sequence");
		if (entity)
			sequence = GDC_SupportModuleComponent.Cast(entity.FindComponent(GDC_SupportModuleComponent));

		if (!sequence)
		{
			Check("Module T_Sequence found", false);
			Finish();
			return;
		}

		int missionsLeft = sequence.GetMissionsLeft();
		if (missionsLeft > 0)
			m_bMissionsSeen = true;

		if (m_bMissionsSeen && missionsLeft == 0)
		{
			Info(string.Format("Client test used the last mission after %1 s; results in the first client's log", Math.Round(StepElapsed())));
			NextStep(20);
			return;
		}

		if (StepElapsed() > 300)
		{
			Check("Client test uses the missions of T_Sequence", false, string.Format("%1 left after 300 s", missionsLeft));
			Finish();
			return;
		}

		RepeatStep(2);
	}
}
