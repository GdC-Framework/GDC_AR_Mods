//! Hold position (GDC_AIHoldPositionSetting): every combat move request (hide from fire, attack moves,
//! flee from a vehicle...) goes to its planned destination brought back inside the current waypoint's
//! completion radius, without cover search.
//! The request is not dropped: the combat logic waits for its end before it goes on (stance, aiming).
//! Fleeing a grenade is left untouched when the setting allows it; the next move brings him back.
modded class SCR_AICombatMoveState
{
	// Set by SCR_AIUtilityComponent.EOnInit (GDC_SCR_AIUtilityComponent_HoldPosition.c)
	SCR_AIUtilityComponent m_GDC_Utility;

	//------------------------------------------------------------------------------------------------
	override void ApplyNewRequest(notnull SCR_AICombatMoveRequestBase request)
	{
		SCR_AICombatMoveRequest_Move move = SCR_AICombatMoveRequest_Move.Cast(request);
		if (move && m_GDC_Utility && m_GDC_Utility.m_OwnerEntity)
		{
			GDC_AIHoldPositionSetting hold = GDC_AIHoldPositionSetting.GetActive(m_GDC_Utility);
			if (hold)
				GDC_HoldPosition(move, hold);
		}

		super.ApplyNewRequest(request);
	}

	//------------------------------------------------------------------------------------------------
	protected void GDC_HoldPosition(notnull SCR_AICombatMoveRequest_Move move, notnull GDC_AIHoldPositionSetting hold)
	{
		vector myPos = m_GDC_Utility.m_OwnerEntity.GetOrigin();
		vector center;
		float radius;
		hold.GetCircle(m_GDC_Utility, myPos, center, radius);

		if (hold.FleesGrenades() && SCR_AIMoveFromGrenadeBehavior.Cast(m_GDC_Utility.GetCurrentAction()))
			return;

		// Destination the request would lead to, as the move nodes compute it
		vector destination;
		if (move.m_eDirection == SCR_EAICombatMoveDirection.CUSTOM_POS)
		{
			destination = move.m_vMovePos;
		}
		else
		{
			vector direction = SCR_AICombatMoveUtils.CalculateMoveDirection(move.m_eDirection, myPos, move.m_vMovePos);
			destination = myPos + direction * (move.m_fMoveDuration_s * SCR_AICombatMoveUtils.GetEstimatedMoveSpeed(move));
		}

		move.m_eDirection = SCR_EAICombatMoveDirection.CUSTOM_POS;
		move.m_vMovePos = GDC_AIHoldPositionSetting.ClampToCircle(destination, center, radius);
		move.m_bTryFindCover = false;
		move.m_bFailIfNoCover = false;
		move.m_vAvoidStraightPathDir = vector.Zero;
		// Do not stand up to move a few meters in the post
		move.m_eStanceMoving = move.m_eStanceEnd;
	}
}
