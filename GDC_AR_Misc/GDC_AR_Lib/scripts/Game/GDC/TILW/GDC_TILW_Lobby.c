//! TILW reaches the lobby through TILW_Lobby only, in #ifdef PS_LOBBY / COALITION_LOBBY blocks. They are compiled out
//! when TILW compiles before the lobby (Reforger Lobby Community listed after it) and always under the original
//! Reforger Lobby, which defines no PS_LOBBY: GetGameMode() and GetOnGameStateChange() then return null, and TILW
//! vehicle crews, spawners without pregame, game start rechecks and start time reset never run.
//! Lobby-neutral fallback on the base game mode: the lobby game modes derive from SCR_BaseGameMode and change state
//! through OnGameStateChanged(), so the result is the same with any lobby, and without one.

//------------------------------------------------------------------------------------------------
modded class SCR_BaseGameMode
{
	protected ref ScriptInvokerInt m_GDC_OnBaseGameStateChange;

	//------------------------------------------------------------------------------------------------
	//! Raised with the new SCR_EGameModeState on every game mode state change
	ScriptInvokerInt GDC_GetOnBaseGameStateChange()
	{
		if (!m_GDC_OnBaseGameStateChange)
			m_GDC_OnBaseGameStateChange = new ScriptInvokerInt();

		return m_GDC_OnBaseGameStateChange;
	}

	//------------------------------------------------------------------------------------------------
	override protected void OnGameStateChanged()
	{
		super.OnGameStateChanged();

		if (m_GDC_OnBaseGameStateChange)
			m_GDC_OnBaseGameStateChange.Invoke(GetState());
	}
}

//------------------------------------------------------------------------------------------------
modded class TILW_Lobby
{
	//------------------------------------------------------------------------------------------------
	//! The running game mode, lobby or not
	override static SCR_BaseGameMode GetGameMode()
	{
		return SCR_BaseGameMode.Cast(GetGame().GetGameMode());
	}

	//------------------------------------------------------------------------------------------------
	//! Game state changes (SCR_EGameModeState) of the running game mode
	override static ScriptInvokerInt GetOnGameStateChange()
	{
		SCR_BaseGameMode gameMode = SCR_BaseGameMode.Cast(GetGame().GetGameMode());
		if (!gameMode)
			return null;

		return gameMode.GDC_GetOnBaseGameStateChange();
	}
}
