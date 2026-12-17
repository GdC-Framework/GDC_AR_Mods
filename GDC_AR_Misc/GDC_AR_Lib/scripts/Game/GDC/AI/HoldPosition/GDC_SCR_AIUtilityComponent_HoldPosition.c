//! Hold position (GDC_AIHoldPositionSetting): gives the combat move state a link to its utility component,
//! which it does not have, so that it can read the agent's settings and position.
modded class SCR_AIUtilityComponent
{
	//------------------------------------------------------------------------------------------------
	override void EOnInit(IEntity owner)
	{
		super.EOnInit(owner);

		if (m_CombatMoveState)
			m_CombatMoveState.m_GDC_Utility = this;
	}
}
