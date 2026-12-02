//! Registers every player in Coalition VON, whatever the game mode.
//! CVON registers a player (player id, TeamSpeak client id, voice range) in its game mode component's
//! OnPlayerConnected. Reforger Lobby's PS_GameModeCoop.OnPlayerConnected doesn't call super, so the game mode
//! components never get it: without this, the TeamSpeak client ids are never stored and nobody is heard in game.
//! The game mode's GetOnPlayerConnected() event is still raised: register from there. CVON doesn't check for a
//! player already registered, so skip players it (or another addon, such as GDC RL-CVON) already registered.
//! Uses no lobby class: works with any lobby, or none.
modded class CVON_VONGameModeComponent
{
	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);

		SCR_BaseGameMode gameMode = SCR_BaseGameMode.Cast(GetGame().GetGameMode());
		if (gameMode)
			gameMode.GetOnPlayerConnected().Insert(GDC_RegisterConnectedPlayer);
	}

	//------------------------------------------------------------------------------------------------
	protected void GDC_RegisterConnectedPlayer(int playerId)
	{
		if (m_aPlayerIds.Contains(playerId))
			return;

		OnPlayerConnected(playerId);
	}
}
