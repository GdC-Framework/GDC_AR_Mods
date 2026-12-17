//! Hold position (GDC_AIHoldPositionSetting): behaviors that move the soldier with their own behavior tree,
//! outside the combat move requests, fail at once while he holds his position.
//! Short explicit list; extend it only if a test shows another way to leave the post.
//! Not listed on purpose: Defend (puts the soldier on his post), Attack and ObserveThreatSystem
//! (they shoot; their moves are combat move requests, kept inside the waypoint radius), Heal (in place).

//------------------------------------------------------------------------------------------------
//! Look for a better position to fire from
modded class SCR_AIFindFirePositionBehavior
{
	override float CustomEvaluate()
	{
		if (GDC_AIHoldPositionSetting.IsHolding(m_Utility))
		{
			Fail();
			return 0;
		}
		return super.CustomEvaluate();
	}
}

//------------------------------------------------------------------------------------------------
//! Back off while looking at the attacker (melee damage)
modded class SCR_AIRetreatWhileLookAtBehavior
{
	override float CustomEvaluate()
	{
		if (GDC_AIHoldPositionSetting.IsHolding(m_Utility))
		{
			Fail();
			return 0;
		}
		return super.CustomEvaluate();
	}
}

//------------------------------------------------------------------------------------------------
//! Back off from a target it cannot fight
modded class SCR_AIRetreatFromTargetBehavior
{
	override float CustomEvaluate()
	{
		if (GDC_AIHoldPositionSetting.IsHolding(m_Utility))
		{
			Fail();
			return 0;
		}
		return super.CustomEvaluate();
	}
}

//------------------------------------------------------------------------------------------------
//! Get away from a danger: also covers the unsafe area and vehicle horn variants, which do not override it
modded class SCR_AIMoveFromDangerBehavior
{
	override float CustomEvaluate()
	{
		if (GDC_AIHoldPositionSetting.IsHolding(m_Utility))
		{
			Fail();
			return 0;
		}
		return super.CustomEvaluate();
	}
}

//------------------------------------------------------------------------------------------------
//! Get away from a grenade (has its own CustomEvaluate), unless the setting lets him flee grenades
modded class SCR_AIMoveFromGrenadeBehavior
{
	override float CustomEvaluate()
	{
		GDC_AIHoldPositionSetting hold = GDC_AIHoldPositionSetting.GetActive(m_Utility);
		if (hold && !hold.FleesGrenades())
		{
			Fail();
			return 0;
		}
		return super.CustomEvaluate();
	}
}

//------------------------------------------------------------------------------------------------
//! Get away from an incoming vehicle (has its own CustomEvaluate)
modded class SCR_AIMoveFromIncomingVehicleBehavior
{
	override float CustomEvaluate()
	{
		if (GDC_AIHoldPositionSetting.IsHolding(m_Utility))
		{
			Fail();
			return 0;
		}
		return super.CustomEvaluate();
	}
}

//------------------------------------------------------------------------------------------------
//! Go and check a noise or a suspicious position
modded class SCR_AIMoveAndInvestigateBehavior
{
	override float CustomEvaluate()
	{
		if (GDC_AIHoldPositionSetting.IsHolding(m_Utility))
		{
			Fail();
			return 0;
		}
		return super.CustomEvaluate();
	}
}

//------------------------------------------------------------------------------------------------
//! Go and heal a wounded comrade
modded class SCR_AIMedicHealBehavior
{
	override float CustomEvaluate()
	{
		if (GDC_AIHoldPositionSetting.IsHolding(m_Utility))
		{
			Fail();
			return 0;
		}
		return super.CustomEvaluate();
	}
}

//------------------------------------------------------------------------------------------------
//! Go and give ammunition to a comrade
modded class SCR_AIProvideAmmoBehavior
{
	override float CustomEvaluate()
	{
		if (GDC_AIHoldPositionSetting.IsHolding(m_Utility))
		{
			Fail();
			return 0;
		}
		return super.CustomEvaluate();
	}
}
