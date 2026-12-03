//! Workaround for Reforger Lobby issue #78 (github.com/JiraF4/PlayableSelector/issues/78).
//! RL's SCR_AIGroup.EOnInit uses Event_OnInit directly when "Set all characters playable" is ticked. Vanilla creates
//! it on demand only (GetOnInit); in game SCR_GroupIdentityComponent does so first, but not in edit mode, so the
//! World Editor stops on a NULL pointer and the group members are not spawned.
//! This override runs before RL's (this addon depends on RL, so it loads after it): in edit mode it clears the
//! option on the instance only (the world file keeps it), in game it makes sure the invoker exists.
//! Remove this addon once RL ships the fix.
modded class SCR_AIGroup
{
	//------------------------------------------------------------------------------------------------
	override void EOnInit(IEntity owner)
	{
		if (m_bSetPlayable)
		{
			if (GetGame().InPlayMode())
				GetOnInit();
			else
				m_bSetPlayable = false;
		}

		super.EOnInit(owner);
	}
}
