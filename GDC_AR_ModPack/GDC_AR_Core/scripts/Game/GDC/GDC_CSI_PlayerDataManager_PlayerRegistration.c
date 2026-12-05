//! Registers every player in COALITION Squad Interface, whatever the game mode.
//! CSI creates a player's data (color team, icons, leader flags) in its game mode component's OnPlayerConnected, then
//! broadcasts it. Reforger Lobby's PS_GameModeCoop.OnPlayerConnected doesn't call super, so the game mode components
//! never get it: no player has CSI data, and every color team request is dropped without a word.
//! The game mode's GetOnPlayerConnected() event is still raised: run CSI's own OnPlayerConnected from there. It is
//! safe to run twice (a game mode that also notifies its components): it keeps a player's data and only clears his
//! reconnection window. Uses no lobby class: works with any lobby, or none.
modded class CSI_PlayerDataManager
{
	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);

		SCR_BaseGameMode gameMode = SCR_BaseGameMode.Cast(GetGame().GetGameMode());
		if (gameMode)
			gameMode.GetOnPlayerConnected().Insert(OnPlayerConnected);
	}
}
