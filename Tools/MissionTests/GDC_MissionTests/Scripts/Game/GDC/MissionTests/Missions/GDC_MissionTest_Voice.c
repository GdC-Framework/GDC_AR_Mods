// GDC_MissionTest_Voice.c
// Path in mod: Scripts/Game/GDC/MissionTests/Missions/GDC_MissionTest_Voice.c

//! Coalition VON in game, with either lobby (run_mission_test.ps1 -Lobby), on the Arland test world. TeamSpeak isn't
//! needed: each client reads what CVON writes for the plugin ($profile:/VONData.json, gains per voice).
//! - each player is registered once in CVON (GDC Core, and the GDC RL-CVON bridge under Community);
//! - in game, both alive and close: each client hears the other with non-zero gains;
//! - the second player is killed, the first one sent 2.2 km away and the dead player's camera placed next to him:
//!   the living player no longer hears the dead one; the dead player's client streams the living one in and listens
//!   from its camera, and hears him: CVON cuts every gain of a dead listener, GDC Core lets direct voices through
//!   while the camera is away from the body (CanHearWhileDead, CVON 3.2.6).
class GDC_MissionTest_Voice : GDC_MissionTest
{
	static const float FAR_X = 900;
	static const float FAR_Z = 2600;

	protected int m_iFirstId;
	protected int m_iSecondId;
	protected ref array<IEntity> m_aSoldiers = {};

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "Voice";
	}

	//------------------------------------------------------------------------------------------------
	override protected void RunStep(int step)
	{
		switch (step)
		{
			case 1: WaitForPlayers(); return;
			case 2: AdvanceLobby(); NextStep(3); return;
			case 3: WaitForState(SCR_EGameModeState.SLOTSELECTION); return;
			case 4: TakeSlot(m_iFirstId, 0); TakeSlot(m_iSecondId, 1); NextStep(5); return;
			case 5: AdvanceLobby(); NextStep(3); return;
			case 6: WaitForState(SCR_EGameModeState.BRIEFING); return;
			case 7: AdvanceLobby(); NextStep(3); return;
			case 8: WaitForControl(); return;
			case 9: KillSecond(); NextStep(20); return;
			case 10: SendFirstAway(); NextStep(10); return;
			case 11: MoveDeadCamera(); NextStep(5); return;
			// The camera may still be settling after the first order: once more
			case 12: MoveDeadCamera(); NextStep(40); return;
			case 13: Finish(); return;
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
			NextStep(10);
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
	//! A cutscene may come first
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
			PS_PlayableManager manager = PS_PlayableManager.GetInstance();
			map<RplId, ref PS_PlayableContainer> playables = manager.GetPlayables();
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

		Check(string.Format("Player %1 takes slot %2", playerId, index), AssignSlot(playerId, m_aSoldiers[index]), Pos(m_aSoldiers[index].GetOrigin()));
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
			CheckCvonRegistration();
			SetInvulnerable(m_aSoldiers[0]);
			// The clients check the direct voice meanwhile (their fade to game takes a few seconds)
			NextStep(45);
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
	//! Each player registered once in CVON: the lobby's game mode skips CVON's own registration; GDC Core and the
	//! GDC RL-CVON bridge both make up for it, and CVON doesn't check for duplicates
	protected void CheckCvonRegistration()
	{
		CVON_VONGameModeComponent cvon = CVON_VONGameModeComponent.GetInstance();
		if (!Check("CVON game mode component found", cvon != null))
			return;

		int first, second;
		foreach (int id : cvon.m_aPlayerIds)
		{
			if (id == m_iFirstId)
				first++;
			else if (id == m_iSecondId)
				second++;
		}
		string detail = string.Format("%1 entries, player %2: %3, player %4: %5", cvon.m_aPlayerIds.Count(), m_iFirstId, first, m_iSecondId, second);
		Check("Each player registered once in CVON", first == 1 && second == 1 && cvon.m_aPlayerIds.Count() == 2, detail);
	}

	//------------------------------------------------------------------------------------------------
	protected void KillSecond()
	{
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(m_aSoldiers[1]);
		SCR_CharacterDamageManagerComponent damageManager = SCR_CharacterDamageManagerComponent.Cast(character.GetDamageManager());
		damageManager.Kill(Instigator.CreateInstigator(null));
		Info("Second player killed");
	}

	//------------------------------------------------------------------------------------------------
	protected void SendFirstAway()
	{
		Check("Second player dead", !IsAlive(m_aSoldiers[1]));
		vector far = GroundPosition(FAR_X, FAR_Z);
		GetController(m_iFirstId).GDC_TestMove(far);
		Info(string.Format("First player sent to %1, %2 m from the corpse", Pos(far), Math.Round(vector.DistanceXZ(far, m_aSoldiers[1].GetOrigin()))));
	}

	//------------------------------------------------------------------------------------------------
	protected void MoveDeadCamera()
	{
		GetController(m_iSecondId).GDC_TestMoveCamera(m_aSoldiers[0].GetOrigin());
	}

	//------------------------------------------------------------------------------------------------
	protected static SCR_PlayerController GetController(int playerId)
	{
		return SCR_PlayerController.Cast(GetGame().GetPlayerManager().GetPlayerController(playerId));
	}
}

//! Client side: what this client's CVON writes for the plugin about the other player.
class GDC_MissionTestClient_Voice : GDC_MissionTest
{
	protected const float SETTLE = 15; // CVON updates who it hears every few seconds

	protected int m_iOtherId;
	protected bool m_bFirst;
	protected string m_sRole;
	protected IEntity m_SecondSoldier;
	protected vector m_vCorpse;

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "Voice (client)";
	}

	//------------------------------------------------------------------------------------------------
	override protected void RunStep(int step)
	{
		switch (step)
		{
			case 1: WaitUntil(InGame(), "game, both players alive and close", SETTLE); return;
			case 2: CheckHeardAlive(); NextStep(1); return;
			case 3: WaitUntil(SecondDead(), "second player dead", SETTLE); return;
			case 4:
				if (m_bFirst)
				{
					CheckDeadNotHeard();
					Finish();
					return;
				}
				NextStep(1);
				return;
			case 5: WaitUntil(CameraFarFromCorpse(), "camera moved far from the corpse", SETTLE); return;
			case 6: CheckDeadListener(); Finish(); return;
		}
	}

	// ----- Phases ---------------------------------------------------------------------------------

	//------------------------------------------------------------------------------------------------
	//! Waits for a condition seen on this client, then leaves CVON time to update
	protected void WaitUntil(bool condition, string phase, float settle)
	{
		if (condition)
		{
			Info(m_sRole + ": " + phase);
			NextStep(settle);
			return;
		}

		if (StepElapsed() > 600)
		{
			Check(m_sRole + ": phase reached: " + phase, false, typename.EnumToString(SCR_EGameModeState, GetGameState()));
			Finish();
			return;
		}

		RepeatStep(1);
	}

	//------------------------------------------------------------------------------------------------
	//! Both slot soldiers alive and close, in game (lobby entities, if any, are far away)
	protected bool InGame()
	{
		PlayerController controller = GetGame().GetPlayerController();
		if (!controller || GetGameState() != SCR_EGameModeState.GAME || GetPlayerCount() < 2)
			return false;

		int firstId = GetPlayerId(0);
		int secondId = GetPlayerId(1);
		m_bFirst = controller.GetPlayerId() == firstId;
		m_iOtherId = firstId;
		m_sRole = "second player";
		if (m_bFirst)
		{
			m_iOtherId = secondId;
			m_sRole = "first player";
		}

		IEntity own = controller.GetControlledEntity();
		IEntity other = GetPlayerEntity(m_iOtherId);
		if (!IsAlive(own) || !IsAlive(other) || own.GetOrigin()[1] > 1000)
			return false;

		return vector.Distance(own.GetOrigin(), other.GetOrigin()) < 200;
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckHeardAlive()
	{
		IEntity own = GetGame().GetPlayerController().GetControlledEntity();
		IEntity other = GetPlayerEntity(m_iOtherId);
		Info(string.Format("%1: other player at %2 m", m_sRole, Math.Round(vector.Distance(own.GetOrigin(), other.GetOrigin()))));

		float left, right;
		string detail;
		bool written = ReadGains(left, right, detail);
		Check(m_sRole + ", game: other player heard (gains written for the plugin)", written && (left > 0 || right > 0), detail);
		m_SecondSoldier = other;
		if (!m_bFirst)
			m_SecondSoldier = own;
	}


	//------------------------------------------------------------------------------------------------
	//! The second player's slot soldier: after the death, Reforger Lobby Community gives the player another entity
	protected bool SecondDead()
	{
		if (!m_bFirst && m_SecondSoldier)
			m_vCorpse = m_SecondSoldier.GetOrigin();

		// On the first player's client the corpse may no longer be streamed in, which counts as dead too
		return !m_SecondSoldier || !IsAlive(m_SecondSoldier);
	}

	//------------------------------------------------------------------------------------------------
	//! The living don't hear the dead: no voice written for the plugin, or one with no gain (Reforger Lobby
	//! Community keeps a lobby room voice for him, silent from the game)
	protected void CheckDeadNotHeard()
	{
		float left, right;
		string detail;
		bool written = ReadGains(left, right, detail);
		Check(m_sRole + ": dead player not heard (gains written for the plugin)", !written || (left == 0 && right == 0), detail);
	}

	//------------------------------------------------------------------------------------------------
	protected bool CameraFarFromCorpse()
	{
		CameraBase camera = GetGame().GetCameraManager().CurrentCamera();
		return camera && vector.DistanceXZ(camera.GetOrigin(), m_vCorpse) > 1000;
	}

	//------------------------------------------------------------------------------------------------
	//! Dead, camera next to the living player, far from the corpse
	protected void CheckDeadListener()
	{
		SCR_PlayerController controller = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		IEntity other = GetPlayerEntity(m_iOtherId);
		CameraBase camera = GetGame().GetCameraManager().CurrentCamera();
		string where = "not streamed in";
		if (other)
			where = string.Format("streamed in, %1 m from the camera, %2 m from the corpse", Math.Round(vector.Distance(other.GetOrigin(), camera.GetOrigin())), Math.Round(vector.DistanceXZ(other.GetOrigin(), m_vCorpse)));

		Check(m_sRole + ", dead: living player near the camera streamed in", other != null, where);

		// Reforger Lobby: the player keeps his corpse and CVON listens from the detached camera. Reforger Lobby
		// Community: he controls another, living entity near the camera. Either way, CVON listens where the camera is.
		IEntity own = controller.GetControlledEntity();
		string ownText = "nothing";
		if (own)
			ownText = string.Format("%1 at %2, alive %3", GetPrefabName(own), Pos(own.GetOrigin()), IsAlive(own));

		Info(string.Format("%1, dead: controls %2", m_sRole, ownText));
		SCR_VONController von = SCR_VONController.Cast(controller.FindComponent(SCR_VONController));
		string listener = "no VON controller";
		bool atCamera;
		if (von)
		{
			atCamera = vector.Distance(von.GetListenerPosition(), camera.GetOrigin()) < 30;
			listener = string.Format("listener at %1, camera at %2, detached from body %3", Pos(von.GetListenerPosition()), Pos(camera.GetOrigin()), von.IsCameraDetachedFromBody());
		}

		Check(m_sRole + ", dead: CVON listens where the camera is", atCamera, listener);

		CVON_VONContainer entry = controller.m_aLocalEntries.Get(m_iOtherId);
		Check(m_sRole + ", dead: living player in the CVON voices", entry != null);

		// CVON cuts every gain of a dead listener; GDC Core lets direct voices through while the camera is away
		// from the body (CanHearWhileDead, CVON 3.2.6)
		float left, right;
		string detail;
		bool written = ReadGains(left, right, detail);
		Check(m_sRole + ", dead: living player near the camera heard (gains written for the plugin)", written && (left > 0 || right > 0), detail);
	}

	// ----- Helpers --------------------------------------------------------------------------------

	//------------------------------------------------------------------------------------------------
	//! Gains CVON last wrote for the plugin. Without TeamSpeak every client id is 0: with two players, the "0"
	//! entry is the other player.
	protected static bool ReadGains(out float left, out float right, out string detail)
	{
		JsonLoadContext json = new JsonLoadContext();
		if (!json.LoadFromFile("$profile:/VONData.json"))
		{
			detail = "no VONData.json";
			return false;
		}

		if (!json.StartObject("0"))
		{
			detail = "no voice in VONData.json";
			return false;
		}

		json.ReadValue("LeftGain", left);
		json.ReadValue("RightGain", right);
		json.EndObject();
		detail = string.Format("left %1, right %2", left, right);
		return true;
	}
}
