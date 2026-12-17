//! Waypoint setting: while the waypoint is current, the group members hold their position.
//! Add it to the Settings of a waypoint (e.g. a Defend waypoint over a post in a trench).
//! Combat moves stay inside the waypoint's completion radius (see GDC_SCR_AICombatMoveState_HoldPosition.c)
//! and the behaviors that walk away on their own fail at once (see GDC_SCR_AIBehaviors_HoldPosition.c).
//! The soldier still aims, shoots, changes stance and heals himself.
//! No action cause: the setting applies to every behavior, whatever its danger level.
[BaseContainerProps()]
class GDC_AIHoldPositionSetting : SCR_AICharacterSetting
{
	[Attribute("0", UIWidgets.CheckBox, "The soldier runs from grenades, then comes back inside the waypoint radius.")]
	protected bool m_bFleeGrenades;

	// Fallback when the group has no current waypoint (setting added by script): first position, radius 0
	protected bool m_bHasPost;
	protected vector m_vPost;

	//------------------------------------------------------------------------------------------------
	override typename GetCategorizationType()
	{
		return GDC_AIHoldPositionSetting;
	}

	//------------------------------------------------------------------------------------------------
	//! The hold position setting that applies to this agent now, or null.
	static GDC_AIHoldPositionSetting GetActive(SCR_AIUtilityComponent utility)
	{
		if (!utility || !utility.m_SettingsComponent)
			return null;

		return GDC_AIHoldPositionSetting.Cast(utility.m_SettingsComponent.GetCurrentSetting(GDC_AIHoldPositionSetting));
	}

	//------------------------------------------------------------------------------------------------
	//! True when the agent of this utility component must hold its position.
	static bool IsHolding(SCR_AIUtilityComponent utility)
	{
		return GetActive(utility) != null;
	}

	//------------------------------------------------------------------------------------------------
	bool FleesGrenades()
	{
		return m_bFleeGrenades;
	}

	//------------------------------------------------------------------------------------------------
	//! The circle the agent must stay in: the group's current waypoint and its completion radius.
	//! Without a current waypoint: the agent's first position given here, radius 0.
	void GetCircle(notnull SCR_AIUtilityComponent utility, vector agentPos, out vector center, out float radius)
	{
		AIAgent agent = utility.GetOwner();
		AIGroup group;
		if (agent)
			group = agent.GetParentGroup();

		AIWaypoint waypoint;
		if (group)
			waypoint = group.GetCurrentWaypoint();

		if (waypoint)
		{
			center = waypoint.GetOrigin();
			radius = waypoint.GetCompletionRadius();
			return;
		}

		if (!m_bHasPost)
		{
			m_vPost = agentPos;
			m_bHasPost = true;
		}

		center = m_vPost;
		radius = 0;
	}

	//------------------------------------------------------------------------------------------------
	//! The given destination, brought back inside the circle when it is outside.
	static vector ClampToCircle(vector destination, vector center, float radius)
	{
		vector offset = destination - center;
		offset[1] = 0;

		float distance = offset.Length();
		if (distance <= radius)
			return destination;

		if (distance < 0.01)
			return center;

		vector clamped = center + offset * (radius / distance);
		clamped[1] = center[1];
		return clamped;
	}
}
