// GDC_MissionTest_PDPFallback.c
// Path in mod: Scripts/Game/GDC/MissionTests/Missions/GDC_MissionTest_PDPFallback.c

//! Targeted test of the Puree de poix fallback triggered by losses only, the Mi-8 intact (~5 min).
//! Same slots as the full test (client 1 = Pilot, client 2 = Voron TL). The reinforcements are forced at
//! once so that the random BTRs exist, then the pilot is killed: 1 player alive of 2 must raise
//! PDP_HALF_LOST, run the fallback event (on-screen message, checked by eye in the client windows)
//! and send two random BTRs to their blocking posts.
class GDC_MissionTest_PDPFallback : GDC_MissionTest_PDP
{
	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "Puree de poix, fallback on losses";
	}

	//------------------------------------------------------------------------------------------------
	override protected void RunStep(int step)
	{
		switch (step)
		{
			case 1: WaitForPlayers(); return;
			case 2: CheckLobby(); return;
			case 3: TakeSlots(); return;
			case 4: AdvanceLobby(); NextStep(8); return;
			case 5: AdvanceLobby(); NextStep(3); return;
			case 6: WaitForControl(); return;
			case 7: ForceReinforcements(); return;
			case 8: KillPilotForFallback(); return;
			case 9: WaitForHalfLost(); return;
			case 10: CheckFallbackOnLosses(); return;
			case 11: CheckBlockersMoving(); return;
			case 12: Finish(); return;
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void ForceReinforcements()
	{
		SetInvulnerable(m_Leader);
		TILW_MissionFrameworkEntity.GetInstance().AdjustMissionFlag("PDP_REINFORCEMENTS", true);
		Info("PDP_REINFORCEMENTS forced by the test, so that the random BTRs spawn");
		NextStep(25);
	}

	//------------------------------------------------------------------------------------------------
	protected void KillPilotForFallback()
	{
		CheckInt("Random BTRs spawned", CountRandomBTRs(), 3);
		Check("No fallback before the losses", !IsFlagSet("PDP_HALF_LOST") && !IsFlagSet("PDP_BTR_BLOCK"));

		SCR_ChimeraCharacter pilot = SCR_ChimeraCharacter.Cast(m_Pilot);
		if (pilot && pilot.GetDamageManager())
		{
			pilot.GetDamageManager().EnableDamageHandling(true);
			pilot.GetDamageManager().SetHealthScaled(0);
		}

		Info("Pilot killed: the fallback message must show in the client windows now");
		NextStep(1);
	}

	//------------------------------------------------------------------------------------------------
	protected void WaitForHalfLost()
	{
		if (IsFlagSet("PDP_HALF_LOST"))
		{
			Check("One player dead of two raises PDP_HALF_LOST", true, string.Format("%1 s after the death", Math.Round(StepElapsed())));
			NextStep(3);
			return;
		}

		if (StepElapsed() > 20)
		{
			Check("One player dead of two raises PDP_HALF_LOST", false, string.Format("pilot alive %1, after 20 s", IsAlive(m_Pilot)));
			NextStep(1);
			return;
		}

		RepeatStep(1);
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckFallbackOnLosses()
	{
		// The dispatcher retries every 5 s until the BTR crews are ready
		bool served = CountBtrsWithWaypoint("WP_BlockBTR_1") == 1 && CountBtrsWithWaypoint("WP_BlockBTR_2") == 1;
		if (!served && StepElapsed() < 60)
		{
			RepeatStep(2);
			return;
		}

		Check("Fallback event ran on losses", IsFlagSet("PDP_BTR_BLOCK"));
		Check("Mi-8 not lost", !IsFlagSet("PDP_HELI_LOST"));
		Info("Random BTR orders: " + DescribeBtrOrders());
		CheckInt("Random BTR sent to block point 1", CountBtrsWithWaypoint("WP_BlockBTR_1"), 1);
		CheckInt("Random BTR sent to block point 2", CountBtrsWithWaypoint("WP_BlockBTR_2"), 1);
		CheckInt("No random BTR sent to the base yet", CountBtrsWithWaypoint("WP_RdmBTR_BaseSAD"), 0);
		Info(string.Format("Blocking BTRs served %1 s after the fallback", Math.Round(StepElapsed())));

		m_aBlockerStart.Clear();
		m_aBlockerOrder.Clear();
		for (int i = 1; i <= 6; i++)
		{
			IEntity btr = GetSlotEntity("PDP_RdmBTR" + i);
			AIGroup group = GetBtrCrewGroup(btr);
			string order;
			if (group && group.GetCurrentWaypoint() && group.GetCurrentWaypoint().GetName().StartsWith("WP_BlockBTR_"))
				order = group.GetCurrentWaypoint().GetName();

			m_aBlockerOrder.Insert(order);
			if (btr)
				m_aBlockerStart.Insert(btr.GetOrigin());
			else
				m_aBlockerStart.Insert(vector.Zero);
		}

		// Also keeps the client windows open for the visual check of the message
		NextStep(BLOCKER_MOVE_DELAY);
	}

	protected static const float BLOCKER_MOVE_DELAY = 60;
	protected static const float BLOCKER_MIN_MOVE = 20;
	protected ref array<vector> m_aBlockerStart = {};
	protected ref array<string> m_aBlockerOrder = {};

	//------------------------------------------------------------------------------------------------
	//! The blocking BTRs drive although the players are 1-1.5 km away (their AI must not be at max LOD).
	//! Measured on the BTRs ordered at the fallback: a close one may already have reached its post.
	protected void CheckBlockersMoving()
	{
		int blockers;
		for (int i = 1; i <= 6; i++)
		{
			IEntity btr = GetSlotEntity("PDP_RdmBTR" + i);
			if (!btr || m_aBlockerOrder[i - 1].IsEmpty())
				continue;

			blockers++;
			float moved = vector.Distance(btr.GetOrigin(), m_aBlockerStart[i - 1]);
			Check(string.Format("PDP_RdmBTR%1 drives to %2", i, m_aBlockerOrder[i - 1]), moved >= BLOCKER_MIN_MOVE, string.Format("%1 m in %2 s", Math.Round(moved), BLOCKER_MOVE_DELAY));
		}

		CheckInt("Blocking BTRs measured", blockers, 2);
		NextStep(1);
	}
}
