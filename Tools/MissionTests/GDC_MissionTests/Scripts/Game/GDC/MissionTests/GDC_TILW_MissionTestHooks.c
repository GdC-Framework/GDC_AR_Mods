// GDC_TILW_MissionTestHooks.c
// Path in mod: Scripts/Game/GDC/MissionTests/GDC_TILW_MissionTestHooks.c

//! Test-only access to TILW trigger timers, for the shortened mission timers (GDC_MissionTest.ScaleMissionTimers).
//! This addon is only loaded by Tools/MissionTests/run_mission_test.ps1: it is never published.
modded class TILW_BaseTriggerEntity
{
	//------------------------------------------------------------------------------------------------
	//! \return false if the trigger has no capture time
	bool GDC_ScaleCaptureTime(float scale)
	{
		if (m_captureTime <= 0)
			return false;

		m_captureTime *= scale;
		return true;
	}
}
