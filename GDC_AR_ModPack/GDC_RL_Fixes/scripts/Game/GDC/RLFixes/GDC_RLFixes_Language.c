//! Reforger Lobby's PS_MissionDataManager.InitData sets the global UI language to ru_ru (for its stats export) and
//! never restores it: in Workbench or on a local host the whole UI turns Russian. This override puts the previous
//! language back right after RL's InitData. Side effect: RL's stats JSON (only uploaded when
//! $profile:StatSender_Config.json exists, unused at GDC) gets names in the server language instead of Russian.
//! Remove once RL stops forcing the language.
modded class PS_MissionDataManager
{
	//------------------------------------------------------------------------------------------------
	override void InitData()
	{
		string language;
		WidgetManager.GetLanguage(language);

		super.InitData();

		WidgetManager.SetLanguage(language);
	}
}
