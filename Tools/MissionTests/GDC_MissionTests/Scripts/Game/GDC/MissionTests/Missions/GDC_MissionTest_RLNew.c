// GDC_MissionTest_RLNew.c
// Path in mod: Scripts/Game/GDC/MissionTests/Missions/GDC_MissionTest_RLNew.c

//! Features added to Reforger Lobby between 1.6.121 and 1.6.127, all on by default, on the Arland test world:
//! - a squad leader frees the slot of a member (slot selection and briefing); a simple member can't;
//! - the automatic Uniforms page of the briefing exists on the clients and opens;
//! - a mission with m_iHardFreezeTime 0 and nothing else (as GDC missions) starts without hard freeze: up to 1.6.121
//!   the lobby prefab brought back 30 s through m_iDisableTime;
//! - a dead player watches a living one in first person, 2.2 km from his corpse, hears him, and stops watching.
class GDC_MissionTest_RLNew : GDC_MissionTest_Voice
{
	protected float m_fGameStart = -1;

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "RLNew";
	}

	//------------------------------------------------------------------------------------------------
	override protected void RunStep(int step)
	{
		switch (step)
		{
			case 1: WaitForPlayers(); return;
			case 2: AdvanceLobby(); NextStep(3); return;
			case 3: WaitForState(SCR_EGameModeState.SLOTSELECTION); return;
			case 4: SetNoHardFreeze(); TakeSortedSlots(); NextStep(3); return;
			case 5: CheckLeader(); OrderRelease(m_iSecondId, m_iFirstId); NextStep(4); return;
			case 6: CheckSlot("Slot selection, member frees the leader's slot: refused", m_iFirstId, true); OrderRelease(m_iFirstId, m_iSecondId); NextStep(4); return;
			case 7: CheckSlot("Slot selection, leader frees the member's slot", m_iSecondId, false); TakeSlot(m_iSecondId, 1); NextStep(3); return;
			case 8: CheckSlot("Freed slot taken again by the same player", m_iSecondId, true); AdvanceLobby(); NextStep(3); return;
			case 9: WaitForState(SCR_EGameModeState.BRIEFING); return;
			// The clients check the Uniforms page meanwhile
			case 10: NextStep(25); return;
			case 11: OrderRelease(m_iFirstId, m_iSecondId); NextStep(4); return;
			case 12: CheckSlot("Briefing, leader frees the member's slot", m_iSecondId, false); TakeSlot(m_iSecondId, 1); NextStep(4); return;
			case 13: CheckSlot("Slot taken again during the briefing", m_iSecondId, true); AdvanceLobby(); NextStep(0.5); return;
			case 14: WaitForGameControl(); return;
			case 15: OrderRelease(m_iFirstId, m_iSecondId); NextStep(4); return;
			case 16: CheckSlot("Game, leader frees the member's slot: refused", m_iSecondId, true); KillSecond(); NextStep(20); return;
			case 17: SendFirstAway(); NextStep(10); return;
			case 18: OrderSpectate(m_iFirstId); NextStep(45); return;
			case 19: CheckWatched(); OrderSpectate(0); NextStep(12); return;
			case 20: Finish(); return;
		}
	}

	//------------------------------------------------------------------------------------------------
	//! The test world keeps the 10 s of the lobby prefab: same value as the GDC missions instead
	protected void SetNoHardFreeze()
	{
		PS_GameModeCoop gameMode = PS_GameModeCoop.Cast(GetGame().GetGameMode());
		Info(string.Format("Hard freeze of the lobby prefab: %1 ms, set to 0", gameMode.GetHardFreezeTime()));
		gameMode.SetHardFreezeTime(0);
	}

	//------------------------------------------------------------------------------------------------
	//! The leader is the first slot of the group in the lobby's own order
	protected void TakeSortedSlots()
	{
		foreach (PS_PlayableContainer container : PS_PlayableManager.GetInstance().GetPlayablesSorted())
		{
			if (container && container.GetPlayableComponent())
				m_aSoldiers.Insert(container.GetPlayableComponent().GetOwner());
		}

		TakeSlot(m_iFirstId, 0);
		TakeSlot(m_iSecondId, 1);
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckLeader()
	{
		PS_PlayableManager manager = PS_PlayableManager.GetInstance();
		Check("First player is the squad leader, second is not", manager.IsPlayerGroupLeader(m_iFirstId) && !manager.IsPlayerGroupLeader(m_iSecondId));
		Info(string.Format("Admins: first %1, second %2 (an admin may free any slot)", SCR_Global.IsAdmin(m_iFirstId), SCR_Global.IsAdmin(m_iSecondId)));
	}

	//------------------------------------------------------------------------------------------------
	protected void OrderRelease(int callerId, int targetId)
	{
		GetController(callerId).GDC_TestReleaseSlot(targetId);
	}

	//------------------------------------------------------------------------------------------------
	protected void OrderSpectate(int targetId)
	{
		GetController(m_iSecondId).GDC_TestSpectate(targetId);
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckSlot(string testName, int playerId, bool expected)
	{
		RplId slot = PS_PlayableManager.GetInstance().GetPlayableByPlayer(playerId);
		Check(testName, (slot != RplId.Invalid()) == expected, string.Format("player %1, slot %2", playerId, slot));
	}

	//------------------------------------------------------------------------------------------------
	protected void WaitForGameControl()
	{
		if (m_fGameStart < 0 && GetGameState() == SCR_EGameModeState.GAME)
			m_fGameStart = Now();

		if (m_fGameStart >= 0 && GetPlayerEntity(m_iFirstId) == m_aSoldiers[0] && GetPlayerEntity(m_iSecondId) == m_aSoldiers[1])
		{
			PS_GameModeCoop gameMode = PS_GameModeCoop.Cast(GetGame().GetGameMode());
			Check("Players control their slot", true, string.Format("%1 s after the game starts", Now() - m_fGameStart));
			CheckInt("No hard freeze with m_iHardFreezeTime 0", gameMode.GetHardFreezeTime(), 0);
			Check("Hard freeze not active in game", !gameMode.IsHardFreezeActive());
			SetInvulnerable(m_aSoldiers[0]);
			NextStep(40);
			return;
		}

		if (StepElapsed() > 90)
		{
			Check("Players control their slot", false, typename.EnumToString(SCR_EGameModeState, GetGameState()));
			Finish();
			return;
		}

		RepeatStep(0.5);
	}

	//------------------------------------------------------------------------------------------------
	//! Being watched must not disturb the living player
	protected void CheckWatched()
	{
		Check("Watched player still alive and in control", IsAlive(m_aSoldiers[0]) && GetPlayerEntity(m_iFirstId) == m_aSoldiers[0], Pos(m_aSoldiers[0].GetOrigin()));
	}
}

//! Client side: Uniforms page, controls at the start, first person view of the dead player.
class GDC_MissionTestClient_RLNew : GDC_MissionTestClient_Voice
{
	protected vector m_vStart;

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "RLNew (client)";
	}

	//------------------------------------------------------------------------------------------------
	override protected void RunStep(int step)
	{
		switch (step)
		{
			case 1: WaitUntil(GetGameState() == SCR_EGameModeState.BRIEFING, "briefing", 8); return;
			case 2: CheckUniformsPage(); NextStep(1); return;
			case 3: WaitUntil(InGame(), "game, both players alive and close", 5); return;
			case 4: CheckNotFrozen(); NextStep(1); return;
			case 5: WaitUntil(SecondDead(), "second player dead", 1); return;
			case 6:
				if (m_bFirst)
				{
					Finish();
					return;
				}
				NextStep(1);
				return;
			case 7: WaitUntil(PS_FirstPersonSpectatorView.IsSpectateActive(), "first person view open", 20); return;
			case 8: CheckFirstPerson(); NextStep(1); return;
			case 9: WaitUntil(!PS_FirstPersonSpectatorView.IsSpectateActive(), "first person view closed", 5); return;
			case 10: CheckBackToSpectator(); Finish(); return;
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckUniformsPage()
	{
		int playerId = GetGame().GetPlayerController().GetPlayerId();
		m_sRole = string.Format("player %1", playerId);
		array<PS_MissionDescription> descriptions = {};
		PS_MissionDescriptionManager.GetInstance().GetDescriptions(descriptions);
		PS_MissionDescription page;
		foreach (PS_MissionDescription description : descriptions)
		{
			if (description && description.IsAutoUniformsPage())
				page = description;
		}

		if (!Check(m_sRole + ", briefing: Uniforms page exists", page != null, string.Format("%1 pages", descriptions.Count())))
			return;

		FactionKey faction = PS_PlayableManager.GetInstance().GetPlayerFactionKey(playerId);
		Check(m_sRole + ", briefing: Uniforms page has cards", PS_MissionDescriptionUniformsUI.HasAnyCards(faction), "faction " + faction);

		// Opens it as a click on its title does
		PS_MissionDescriptionUI ui;
		MenuBase menu = GetGame().GetMenuManager().GetTopMenu();
		if (menu && menu.GetRootWidget())
		{
			Widget widget = menu.GetRootWidget().FindAnyWidget("MissionDescriptionFrame");
			if (widget)
				ui = PS_MissionDescriptionUI.Cast(widget.FindHandler(PS_MissionDescriptionUI));
		}

		if (Check(m_sRole + ", briefing: mission description panel found", ui != null))
		{
			ui.SwitchContent(page);
			Info(m_sRole + ": Uniforms page opened");
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckNotFrozen()
	{
		SCR_ChimeraCharacter own = SCR_ChimeraCharacter.Cast(GetGame().GetPlayerController().GetControlledEntity());
		CharacterControllerComponent controller = own.GetCharacterController();
		Check(m_sRole + ", game: movement and weapon controls enabled a few seconds after the start", !controller.GetDisableMovementControls() && !controller.GetDisableWeaponControls());
		m_SecondSoldier = own;
		if (m_bFirst)
			m_SecondSoldier = GetPlayerEntity(m_iOtherId);
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckFirstPerson()
	{
		PS_FirstPersonSpectatorView view = PS_FirstPersonSpectatorView.GetInstance();
		Check(m_sRole + ", dead: still in first person after 20 s, on the living player", PS_FirstPersonSpectatorView.IsSpectateActive() && view.GetTargetPlayerId() == m_iOtherId, string.Format("target %1", view.GetTargetPlayerId()));
		Check(m_sRole + ", dead: first person view receives the player's pose", view.HasSignal());

		IEntity other = GetPlayerEntity(m_iOtherId);
		vector eye = view.GetCameraPosition();
		string detail = "living player not streamed in, view at " + Pos(eye);
		float distance = 9999;
		if (other)
		{
			distance = vector.Distance(eye, other.GetOrigin());
			detail = string.Format("view %1 m from his feet, %2 m from the corpse", distance, Math.Round(vector.DistanceXZ(eye, m_vCorpse)));
		}
		Check(m_sRole + ", dead: view at the living player's eyes", distance < 3, detail);

		CameraBase camera = GetGame().GetCameraManager().CurrentCamera();
		if (camera)
			Info(string.Format("%1, dead: current camera at %2", m_sRole, Pos(camera.GetOrigin())));

		float left, right;
		bool written = ReadGains(left, right, detail);
		Check(m_sRole + ", dead, first person: living player heard (gains written for the plugin)", written && (left > 0 || right > 0), detail);
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckBackToSpectator()
	{
		CameraBase camera = GetGame().GetCameraManager().CurrentCamera();
		Check(m_sRole + ", dead: back to the free spectator camera", SCR_ManualCamera.Cast(camera) != null, string.Format("%1", camera));
	}
}

//! Test-only orders for the lobby features, run on the client that owns the controller.
modded class SCR_PlayerController
{
	//------------------------------------------------------------------------------------------------
	//! Asks the lobby to free another player's slot, as the slot menu does. Server only.
	void GDC_TestReleaseSlot(int targetId)
	{
		Rpc(GDC_RpcDo_TestReleaseSlot, targetId);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void GDC_RpcDo_TestReleaseSlot(int targetId)
	{
		PS_PlayableControllerComponent lobby = PS_PlayableControllerComponent.Cast(FindComponent(PS_PlayableControllerComponent));
		if (lobby)
			lobby.LeaderReleaseSlot_C(targetId);
	}

	//------------------------------------------------------------------------------------------------
	//! Watches a player in first person, as the spectator list does; 0 stops. Server only.
	void GDC_TestSpectate(int targetId)
	{
		Rpc(GDC_RpcDo_TestSpectate, targetId);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void GDC_RpcDo_TestSpectate(int targetId)
	{
		PS_FirstPersonSpectatorComponent spectator = PS_FirstPersonSpectatorComponent.Cast(FindComponent(PS_FirstPersonSpectatorComponent));
		if (!spectator)
		{
			Print("[GDC_MissionTest] FAIL first person component missing on the player controller", LogLevel.ERROR);
			return;
		}

		if (targetId > 0)
			spectator.RequestSpectate(targetId, true);
		else
			spectator.RequestStopSpectate();
	}
}
