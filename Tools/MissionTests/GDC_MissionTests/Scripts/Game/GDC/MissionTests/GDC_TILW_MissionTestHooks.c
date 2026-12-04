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

//! The Tilw scenario checks what TILW does by itself at the game start: GDC AR Lib's own recheck
//! (GDC_TILW_MissionFrameworkEntity_GameStart.c) is switched off for it.
modded class TILW_MissionFrameworkEntity
{
	//------------------------------------------------------------------------------------------------
	override protected void GDC_WaitForGameStart()
	{
		string missionName;
		if (System.GetCLIParam("gdcTest", missionName) && missionName == "Tilw")
		{
			GetGame().GetCallqueue().Remove(GDC_WaitForGameStart);
			Print("[GDC_MissionTest] INFO GDC AR Lib game start recheck switched off for the Tilw scenario");
			return;
		}

		super.GDC_WaitForGameStart();
	}
}
