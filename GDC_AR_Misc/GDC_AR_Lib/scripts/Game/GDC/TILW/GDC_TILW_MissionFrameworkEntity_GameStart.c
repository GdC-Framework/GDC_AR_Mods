//! Rechecks the TILW mission event conditions when the game starts (game mode state GAME).
//! TILW does it through TILW_Lobby.GetOnGameStateChange(), whose lobby code is compiled out since TILW loads
//! before the lobby addons (Reforger Lobby): without this, an event that is not a pregame event only runs at the
//! next flag change, which can come long after the game start. Lobby-neutral: reads the vanilla game mode state,
//! the same one TILW_MissionEvent.EvalExpression checks. A second recheck is harmless: an event runs once.
//! Server only.
modded class TILW_MissionFrameworkEntity
{
	protected static const int GDC_GAME_START_POLL_MS = 500;

	//------------------------------------------------------------------------------------------------
	override void EOnInit(IEntity owner)
	{
		super.EOnInit(owner);

		if (!GetGame().InPlayMode() || !Replication.IsServer())
			return;

		GetGame().GetCallqueue().CallLater(GDC_WaitForGameStart, GDC_GAME_START_POLL_MS, true);
	}

	//------------------------------------------------------------------------------------------------
	protected void GDC_WaitForGameStart()
	{
		SCR_BaseGameMode gameMode = SCR_BaseGameMode.Cast(GetGame().GetGameMode());
		if (!gameMode || gameMode.GetState() != SCR_EGameModeState.GAME)
			return;

		GetGame().GetCallqueue().Remove(GDC_WaitForGameStart);
		Print("GDC | TILW conditions rechecked at the game start", LogLevel.NORMAL);
		RecheckConditions();
	}
}
