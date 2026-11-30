// GDC_MissionTest_CSI_Hooks.c
// Path in mod: Scripts/Game/GDC/MissionTests/Missions/GDC_MissionTest_CSI_Hooks.c

//! Test-only access to COALITION Squad Interface's internal state, and traces of every color team change, for the
//! CSI scenario (GDC_MissionTest_CSI.c). The traces show where a request stops: asked on the server, then applied on
//! each machine. This addon is only loaded by Tools/MissionTests/run_mission_test.ps1: it is never published.

//------------------------------------------------------------------------------------------------
modded class CSI_RplToAuthorityManager
{
	//! \return false if the server would drop this player's requests silently (link read once, in OnPostInit)
	bool GDC_HasBroadcastManager()
	{
		return m_RplBroadcastManager != null;
	}
}

//------------------------------------------------------------------------------------------------
modded class CSI_RplBroadcastManager
{
	//------------------------------------------------------------------------------------------------
	//! Server: a request from a client (RpcAsk_UpdatePlayerColorTeam) or a reset (ClearGroupSpecificData).
	override void UpdatePlayerColorTeam(PlayerId playerID, CSI_EColorTeam colorTeam)
	{
		string current = "no data";
		CSI_PlayerData playerData = GetPlayerData(playerID);
		if (playerData)
			current = typename.EnumToString(CSI_EColorTeam, playerData.GetColorTeam());

		string outcome = "broadcast";
		if (playerData && playerData.GetColorTeam() == colorTeam)
			outcome = "skipped, already set";

		Print(string.Format("[GDC_MissionTest] INFO CSI trace, server: color %1 for player %2 (has %3): %4", typename.EnumToString(CSI_EColorTeam, colorTeam), playerID, current, outcome));
		super.UpdatePlayerColorTeam(playerID, colorTeam);
	}
}

//------------------------------------------------------------------------------------------------
modded class CSI_PlayerDataManager
{
	//------------------------------------------------------------------------------------------------
	//! Every machine: the broadcast is applied here.
	override void UpdatePlayerColorTeam(PlayerId playerID, CSI_EColorTeam colorTeam)
	{
		string machine = "server";
		if (!Replication.IsServer())
			machine = string.Format("client of player %1", SCR_PlayerController.GetLocalPlayerId());

		string previous = "no data";
		CSI_PlayerData playerData = GetPlayerData(playerID);
		if (playerData)
			previous = typename.EnumToString(CSI_EColorTeam, playerData.GetColorTeam());

		Print(string.Format("[GDC_MissionTest] INFO CSI trace, %1: player %2 set to %3 (was %4)", machine, playerID, typename.EnumToString(CSI_EColorTeam, colorTeam), previous));
		super.UpdatePlayerColorTeam(playerID, colorTeam);
	}
}
