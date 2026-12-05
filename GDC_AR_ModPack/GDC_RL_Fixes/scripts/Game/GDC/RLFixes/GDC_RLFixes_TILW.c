//! TILW reaches Reforger Lobby in #ifdef PS_LOBBY blocks (tickets, respawn, open slots, markers...), but the original
//! Reforger Lobby defines no PS_LOBBY: only Reforger Lobby Community does. A #define applies to the scripts compiled
//! after it. This addon depends on RL, so TILW sees the flag only when it is compiled after RL as well: the one order
//! in which its PS_LOBBY code compiles (its modded SCR_AIGroup overrides RL's MakePlayable). When TILW is compiled
//! before this addon, nothing changes for it, and GDC AR Lib's fallback keeps its game start features working.
#define PS_LOBBY

//------------------------------------------------------------------------------------------------
//! Tells the server log when TILW was compiled without its Reforger Lobby code: list this addon with RL, before
//! GDC AR Lib (which brings TILW), in the server mods.
modded class PS_GameModeCoop
{
	//------------------------------------------------------------------------------------------------
	override void OnGameStart()
	{
		super.OnGameStart();

		if (!Replication.IsServer() || !GetGame().InPlayMode())
			return;

		// TILW_PS_OtherGameMode only exists when TILW was compiled with PS_LOBBY
		typename framework = "TILW_MissionFrameworkEntity".ToType();
		typename lobbyCode = "TILW_PS_OtherGameMode".ToType();
		if (framework && !lobbyCode)
			Print("GDC RL Fixes | TILW was compiled before Reforger Lobby: its lobby features (tickets, respawn, open slots, markers) are off. List GDC RL Fixes with Reforger Lobby, before GDC AR Lib, in the server mods.", LogLevel.ERROR);
	}
}
