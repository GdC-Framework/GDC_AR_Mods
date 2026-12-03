//! A dead player hears the living around his spectator camera, in Coalition VON.
//! CVON cuts every voice of a listener whose character is dead. Under Reforger Lobby the dead player keeps his corpse
//! and watches from a spectator camera, so the cut would last the whole game: he would hear nobody. CVON 3.2.6
//! added the hook CanHearWhileDead for this (Coalition-VON PR #50, asked by GDC).
//! Allowed: direct voices only, and only while the camera has left the body (CVON's own test, more than 30 m), as
//! CVON then already listens from the camera. Not allowed: radios, speakers and intercoms, and the voices around
//! the corpse while the camera stays on it (death screen).
//! Needs Coalition VON 3.2.6 or later. Uses no lobby class.
modded class SCR_VONController
{
	//------------------------------------------------------------------------------------------------
	override bool CanHearWhileDead(int playerId, CVON_VONContainer container)
	{
		if (super.CanHearWhileDead(playerId, container))
			return true;

		if (!container || container.m_eVonType != CVON_EVONType.DIRECT || container.m_bOnIntercom)
			return false;

		return IsCameraDetachedFromBody();
	}
}
