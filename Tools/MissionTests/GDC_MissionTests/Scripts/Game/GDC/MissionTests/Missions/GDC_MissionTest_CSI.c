// GDC_MissionTest_CSI.c
// Path in mod: Scripts/Game/GDC/MissionTests/Missions/GDC_MissionTest_CSI.c

//! COALITION Squad Interface color teams on a dedicated server, on the Arland test world (Reforger Lobby).
//! Defect of the game of 2026-11-22 (CSI 1.9.7, still there in 1.9.12): clicking a color in the group menu did
//! nothing, for every player. The server orders a client to ask for a color (GDC_MissionTest_CSI_Client.c), then checks
//! the color in its own CSI data and has both clients check theirs. Each request uses another color, so that a check
//! never passes on an older value. Cases:
//! 1. game: the leader asks by CSI's direct call (no menu);
//! 2. the same call in slot selection and in briefing;
//! 3. game: the leader goes through the group menu (group tile, player tile, color button);
//! 4. game: the other player sets his own color from the CSI player menu;
//! 5. the other player leaves and comes back (the launcher restarts his client): he must see the leader's color set
//!    while he was away, then a new request for him and his own request must work.
//! Each request and its outcome on every machine are traced (GDC_MissionTest_CSI_Hooks.c).
class GDC_MissionTest_CSI : GDC_MissionTest
{
	protected const float REQUEST_DELAY = 5;	//!< seconds for a direct request to go to the server and back
	protected const float MENU_DELAY = 10;		//!< the same through a menu (opening, clicking, closing)

	protected static GDC_MissionTest_CSI s_Instance;

	protected int m_iFirstId;
	protected int m_iSecondId;
	protected int m_iLeaderId;
	protected int m_iMemberId;
	protected int m_iRejoinedId;
	protected string m_sMemberName;
	protected int m_iClientChecks;
	protected ref array<IEntity> m_aSoldiers = {};
	protected ref set<int> m_aReadyPlayers = new set<int>();

	//------------------------------------------------------------------------------------------------
	void GDC_MissionTest_CSI()
	{
		s_Instance = this;
	}

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "CSI color teams";
	}

	//------------------------------------------------------------------------------------------------
	override protected void RunStep(int step)
	{
		switch (step)
		{
			case 1: WaitForPlayers(); return;
			case 2: ProbeServer("preview"); AdvanceLobby(); NextStep(3); return;
			case 3: WaitForState(SCR_EGameModeState.SLOTSELECTION); return;
			case 4: TakeSlot(m_iFirstId, 0); TakeSlot(m_iSecondId, 1); NextStep(10); return;

			// Case 2: lobby phases
			case 5: ProbeServer("slot selection"); Ask(m_iFirstId, GDC_ECSITestPath.DIRECT, m_iSecondId, CSI_EColorTeam.YELLOW, "case 2, slot selection"); NextStep(REQUEST_DELAY); return;
			case 6: ExpectAll(m_iSecondId, CSI_EColorTeam.YELLOW, "case 2, slot selection"); AdvanceLobby(); NextStep(3); return;
			case 7: WaitForState(SCR_EGameModeState.BRIEFING); return;
			case 8: Ask(m_iFirstId, GDC_ECSITestPath.DIRECT, m_iSecondId, CSI_EColorTeam.GREEN, "case 2, briefing"); NextStep(REQUEST_DELAY); return;
			case 9: ExpectAll(m_iSecondId, CSI_EColorTeam.GREEN, "case 2, briefing"); AdvanceLobby(); NextStep(3); return;
			case 10: WaitForControl(); return;

			// Cases 1, 3, 4: game
			case 11: SetGroupRoles(); ProbeServer("game"); Ask(m_iLeaderId, GDC_ECSITestPath.DIRECT, m_iMemberId, CSI_EColorTeam.RED, "case 1, game, direct call"); NextStep(REQUEST_DELAY); return;
			case 12: ExpectAll(m_iMemberId, CSI_EColorTeam.RED, "case 1, game, direct call"); Ask(m_iLeaderId, GDC_ECSITestPath.GROUP_MENU, m_iMemberId, CSI_EColorTeam.BLUE, "case 3, game, group menu"); NextStep(MENU_DELAY); return;
			case 13: ExpectAll(m_iMemberId, CSI_EColorTeam.BLUE, "case 3, game, group menu"); Ask(m_iMemberId, GDC_ECSITestPath.OWN_MENU, m_iMemberId, CSI_EColorTeam.YELLOW, "case 4, game, own menu"); NextStep(MENU_DELAY); return;

			// Case 5: leave and come back
			case 14: ExpectAll(m_iMemberId, CSI_EColorTeam.YELLOW, "case 4, game, own menu"); Ask(m_iLeaderId, GDC_ECSITestPath.DIRECT, m_iLeaderId, CSI_EColorTeam.GREEN, "case 5, leader's own color"); NextStep(REQUEST_DELAY); return;
			case 15: ExpectAll(m_iLeaderId, CSI_EColorTeam.GREEN, "case 5, leader's own color"); MemberLeaves(); NextStep(2); return;
			case 16: WaitForLeave(); return;
			case 17: WaitForRejoin(); return;
			case 18: CheckAfterRejoin(); NextStep(REQUEST_DELAY); return;
			case 19: ExpectAll(m_iRejoinedId, CSI_EColorTeam.RED, "case 5, after rejoining, leader's request"); Ask(m_iRejoinedId, GDC_ECSITestPath.DIRECT, m_iRejoinedId, CSI_EColorTeam.BLUE, "case 5, after rejoining, own request"); NextStep(REQUEST_DELAY); return;
			case 20: ExpectAll(m_iRejoinedId, CSI_EColorTeam.BLUE, "case 5, after rejoining, own request"); NextStep(5); return;
			case 21: Info(string.Format("Client checks received: %1", m_iClientChecks)); Finish(); return;
		}
	}

	// ----- Client reports -------------------------------------------------------------------------

	//------------------------------------------------------------------------------------------------
	//! Called by SCR_PlayerController.GDC_RpcAsk_CSITestReport, on the server.
	static void OnClientReport(int playerId, bool isCheck, string name, bool passed, string detail)
	{
		if (s_Instance)
			s_Instance.ClientReport(playerId, isCheck, name, passed, detail);
	}

	//------------------------------------------------------------------------------------------------
	protected void ClientReport(int playerId, bool isCheck, string name, bool passed, string detail)
	{
		if (name == "READY")
		{
			m_aReadyPlayers.Insert(playerId);
			Info(string.Format("Client of player %1 ready (%2)", playerId, detail));
			return;
		}

		string line = string.Format("client of player %1, %2", playerId, name);
		if (!isCheck)
		{
			Info(line);
			return;
		}

		m_iClientChecks++;
		Check(line, passed, detail);
	}

	// ----- Orders and checks ----------------------------------------------------------------------

	//------------------------------------------------------------------------------------------------
	protected SCR_PlayerController GetController(int playerId)
	{
		return SCR_PlayerController.Cast(GetGame().GetPlayerManager().GetPlayerController(playerId));
	}

	//------------------------------------------------------------------------------------------------
	protected void Ask(int askingId, GDC_ECSITestPath path, int targetId, int color, string label)
	{
		SCR_PlayerController controller = GetController(askingId);
		if (!Check(label + ": asking player connected", controller != null, string.Format("player %1", askingId)))
			return;

		Info(string.Format("%1: player %2 asks %3 for player %4 by %5", label, askingId, GDC_CSITest.ColorName(color), targetId, typename.EnumToString(GDC_ECSITestPath, path)));
		controller.GDC_CSITestAsk(path, targetId, color, label);
	}

	//------------------------------------------------------------------------------------------------
	//! Checks the server's CSI data, and orders every connected client to check its own.
	protected void ExpectAll(int targetId, int color, string label)
	{
		int seen = GDC_CSITest.GetColor(targetId);
		Check(string.Format("server, %1: player %2 is %3", label, targetId, GDC_CSITest.ColorName(color)), seen == color, GDC_CSITest.ColorOrNone(seen));

		array<int> players = {};
		GetGame().GetPlayerManager().GetPlayers(players);
		foreach (int playerId : players)
		{
			SCR_PlayerController controller = GetController(playerId);
			if (controller)
				controller.GDC_CSITestExpect(targetId, color, label);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! The server ends of what a request needs: CSI's managers, each player's request bridge and its link to the
	//! broadcast manager, each player's data.
	protected void ProbeServer(string label)
	{
		CSI_PlayerDataManager dataManager = CSI_PlayerDataManager.GetInstance();
		Check("server, " + label + ": CSI player data manager exists", dataManager != null, GDC_CSITest.DescribeData());
		Check("server, " + label + ": CSI broadcast manager exists", CSI_RplBroadcastManager.GetInstance() != null);

		array<int> players = {};
		GetGame().GetPlayerManager().GetPlayers(players);
		foreach (int playerId : players)
		{
			string where;
			CSI_RplToAuthorityManager toAuthority = GDC_CSITest.FindToAuthority(GetController(playerId), where);
			bool linked = toAuthority && toAuthority.GDC_HasBroadcastManager();
			Check(string.Format("server, %1: player %2's request bridge is linked to the broadcast manager", label, playerId), linked, "bridge " + where);
			int color = GDC_CSITest.GetColor(playerId);
			Check(string.Format("server, %1: player %2 has CSI data", label, playerId), color >= 0, GDC_CSITest.ColorOrNone(color));
		}
	}

	// ----- Lobby and game -------------------------------------------------------------------------

	//------------------------------------------------------------------------------------------------
	//! Both clients connected and holding their CSI data
	protected void WaitForPlayers()
	{
		if (GetPlayerCount() >= 2 && GetGameState() != SCR_EGameModeState.NULL)
		{
			m_iFirstId = GetPlayerId(0);
			m_iSecondId = GetPlayerId(1);
			if (m_aReadyPlayers.Contains(m_iFirstId) && m_aReadyPlayers.Contains(m_iSecondId))
			{
				PlayerManager playerManager = GetGame().GetPlayerManager();
				Info(string.Format("Players connected: first %1 (%2), second %3 (%4), state %5", m_iFirstId, playerManager.GetPlayerName(m_iFirstId), m_iSecondId, playerManager.GetPlayerName(m_iSecondId), typename.EnumToString(SCR_EGameModeState, GetGameState())));
				NextStep(5);
				return;
			}
		}

		if (StepElapsed() > 600)
		{
			Check("Two clients connected and ready", false, string.Format("%1 players, %2 ready after 600 s", GetPlayerCount(), m_aReadyPlayers.Count()));
			Finish();
			return;
		}

		RepeatStep(2);
	}

	//------------------------------------------------------------------------------------------------
	protected void WaitForState(SCR_EGameModeState state)
	{
		if (GetGameState() == state)
		{
			Info("State " + typename.EnumToString(SCR_EGameModeState, state));
			NextStep(5);
			return;
		}

		if (StepElapsed() > 60)
		{
			Check("Lobby reaches " + typename.EnumToString(SCR_EGameModeState, state), false, typename.EnumToString(SCR_EGameModeState, GetGameState()));
			Finish();
			return;
		}

		RepeatStep(1);
	}

	//------------------------------------------------------------------------------------------------
	protected void TakeSlot(int playerId, int index)
	{
		if (m_aSoldiers.IsEmpty())
		{
			map<RplId, ref PS_PlayableContainer> playables = PS_PlayableManager.GetInstance().GetPlayables();
			foreach (RplId id, PS_PlayableContainer container : playables)
			{
				if (container && container.GetPlayableComponent())
					m_aSoldiers.Insert(container.GetPlayableComponent().GetOwner());
			}
		}

		if (!m_aSoldiers.IsIndexValid(index))
		{
			Check("Playable slot " + index + " exists", false, string.Format("%1 slots", m_aSoldiers.Count()));
			Finish();
			return;
		}

		Check(string.Format("Player %1 takes slot %2", playerId, index), AssignSlot(playerId, m_aSoldiers[index]));
	}

	//------------------------------------------------------------------------------------------------
	protected void WaitForControl()
	{
		// A cutscene or a slow briefing: ask again
		if (GetGameState() == SCR_EGameModeState.BRIEFING && StepElapsed() > 10 && StepElapsed() < 12)
			AdvanceLobby();

		if (GetPlayerEntity(m_iFirstId) == m_aSoldiers[0] && GetPlayerEntity(m_iSecondId) == m_aSoldiers[1])
		{
			Check("Players control their slot", true, string.Format("%1 s", Math.Round(StepElapsed())));
			SetInvulnerable(m_aSoldiers[0]);
			SetInvulnerable(m_aSoldiers[1]);
			// Group membership and the fade to game take a few seconds
			NextStep(15);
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
	//! The leader asks for the others, as in a real game
	protected void SetGroupRoles()
	{
		m_iLeaderId = m_iFirstId;
		m_iMemberId = m_iSecondId;

		SCR_GroupsManagerComponent groupsManager = SCR_GroupsManagerComponent.GetInstance();
		SCR_AIGroup firstGroup;
		SCR_AIGroup secondGroup;
		if (groupsManager)
		{
			firstGroup = groupsManager.GetPlayerGroup(m_iFirstId);
			secondGroup = groupsManager.GetPlayerGroup(m_iSecondId);
		}

		if (!Check("Both players in the same group", firstGroup && firstGroup == secondGroup))
			return;

		if (firstGroup.IsPlayerLeader(m_iSecondId))
		{
			m_iLeaderId = m_iSecondId;
			m_iMemberId = m_iFirstId;
		}

		Check("A player leads the group", firstGroup.IsPlayerLeader(m_iLeaderId), string.Format("leader %1, member %2", m_iLeaderId, m_iMemberId));
	}

	//------------------------------------------------------------------------------------------------
	protected void MemberLeaves()
	{
		m_sMemberName = GetGame().GetPlayerManager().GetPlayerName(m_iMemberId);
		int readyIndex = m_aReadyPlayers.Find(m_iMemberId);
		if (readyIndex >= 0)
			m_aReadyPlayers.Remove(readyIndex);
		Info(string.Format("Player %1 (%2) leaves", m_iMemberId, m_sMemberName));
		GetController(m_iMemberId).GDC_CSITestLeave();
	}

	//------------------------------------------------------------------------------------------------
	//! Once he is gone, the launcher restarts his client: it watches for the RELAUNCH line
	protected void WaitForLeave()
	{
		if (GetPlayerCount() == 1)
		{
			Check("Member leaves the server", true, string.Format("%1 s", Math.Round(StepElapsed())));
			Print(TAG + "RELAUNCH " + m_sMemberName);
			NextStep(5);
			return;
		}

		if (StepElapsed() > 60)
		{
			Check("Member leaves the server", false, string.Format("%1 players after 60 s", GetPlayerCount()));
			Finish();
			return;
		}

		RepeatStep(1);
	}

	//------------------------------------------------------------------------------------------------
	protected void WaitForRejoin()
	{
		array<int> players = {};
		GetGame().GetPlayerManager().GetPlayers(players);
		foreach (int playerId : players)
		{
			if (playerId == m_iLeaderId || !m_aReadyPlayers.Contains(playerId))
				continue;

			m_iRejoinedId = playerId;
			Check("Member comes back", true, string.Format("player %1 (was %2), %3 s", m_iRejoinedId, m_iMemberId, Math.Round(StepElapsed())));
			// His client finishes loading meanwhile
			NextStep(15);
			return;
		}

		if (StepElapsed() > 600)
		{
			Check("Member comes back", false, "not ready after 600 s");
			Finish();
			return;
		}

		RepeatStep(2);
	}

	//------------------------------------------------------------------------------------------------
	//! The rejoined client must see the leader's color, set while he was away (CSI sends the data to joining clients)
	protected void CheckAfterRejoin()
	{
		ProbeServer("after rejoining");
		Info(string.Format("Rejoined player %1 is %2 on the server", m_iRejoinedId, GDC_CSITest.ColorOrNone(GDC_CSITest.GetColor(m_iRejoinedId))));

		SCR_PlayerController controller = GetController(m_iRejoinedId);
		if (controller)
			controller.GDC_CSITestExpect(m_iLeaderId, CSI_EColorTeam.GREEN, "case 5, after rejoining, leader's color set before");

		Ask(m_iLeaderId, GDC_ECSITestPath.DIRECT, m_iRejoinedId, CSI_EColorTeam.RED, "case 5, after rejoining, leader's request");
	}
}
