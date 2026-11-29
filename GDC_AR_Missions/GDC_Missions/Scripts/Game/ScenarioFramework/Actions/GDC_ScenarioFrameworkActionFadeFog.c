//! Fades the fog amount from its current value to a target value over a duration, then keeps it there.
//! On a dedicated server the current value is taken from the weather state (see GetStartFogAmount).
//! A weather state transition (vanilla ChangeWeather) does not fade the fog: it switches it at once.
//! This action drives the weather manager fog override step by step instead (server side, replicated
//! by the manager, as the Game Master weather setting does). The override stays on at the end:
//! releasing it would bring the weather state's fog back at once. Lighting and sky are left untouched.
[BaseContainerProps(), SCR_ContainerActionTitle()]
class GDC_ScenarioFrameworkActionFadeFog : SCR_ScenarioFrameworkActionBase
{
	[Attribute("0", UIWidgets.Slider, desc: "Fog amount at the end of the fade", params: "0 1 0.01")]
	float m_fTargetFogAmount;

	[Attribute("600", params: "1 inf", desc: "Duration of the fade [s]")]
	float m_fDuration;

	[Attribute("2", params: "0.1 inf", desc: "Time between two fog updates [s]")]
	float m_fStep;

	protected float m_fStartFogAmount;
	protected float m_fElapsed;

	//------------------------------------------------------------------------------------------------
	override void OnActivate(IEntity object)
	{
		if (!CanActivate())
			return;

		BaseWeatherManagerEntity manager = GetWeatherManager();
		if (!manager)
		{
			Print("GDC_ScenarioFrameworkActionFadeFog: no weather manager, fog left as is.", LogLevel.ERROR);
			return;
		}

		m_fStartFogAmount = GetStartFogAmount(manager);
		m_fElapsed = 0;
		Print(string.Format("GDC_ScenarioFrameworkActionFadeFog: fog %1 -> %2 over %3 s.", m_fStartFogAmount, m_fTargetFogAmount, m_fDuration), LogLevel.NORMAL);

		SCR_ScenarioFrameworkSystem.GetCallQueuePausable().Remove(UpdateFog);
		SCR_ScenarioFrameworkSystem.GetCallQueuePausable().CallLater(UpdateFog, m_fStep * 1000, true);
	}

	//------------------------------------------------------------------------------------------------
	protected void UpdateFog()
	{
		BaseWeatherManagerEntity manager = GetWeatherManager();
		if (!manager)
		{
			SCR_ScenarioFrameworkSystem.GetCallQueuePausable().Remove(UpdateFog);
			return;
		}

		m_fElapsed += m_fStep;
		float progress = Math.Clamp(m_fElapsed / m_fDuration, 0, 1);
		manager.SetFogAmountOverride(true, Math.Lerp(m_fStartFogAmount, m_fTargetFogAmount, progress));

		if (progress >= 1)
		{
			SCR_ScenarioFrameworkSystem.GetCallQueuePausable().Remove(UpdateFog);
			Print("GDC_ScenarioFrameworkActionFadeFog: fade done.", LogLevel.NORMAL);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Fog to start from. A dedicated server does not compute the fog (only the machines that render it
	//! do): it reads 0 there. Then use the middle of the fog range of the current weather state's start
	//! variant, which is what the clients show within a few hundredths.
	protected float GetStartFogAmount(notnull BaseWeatherManagerEntity manager)
	{
		float fog = manager.GetFogAmount();
		if (fog > 0 || manager.IsFogAmountOverridden())
			return fog;

		WeatherState state = manager.GetCurrentWeatherState();
		if (!state)
			return fog;

		array<ref WeatherVariant> variants = {};
		state.GetVariantsList(variants);
		int index = state.GetStartVariantIndex();
		if (!variants.IsIndexValid(index) || !variants[index].GetFogPattern())
			return fog;

		WeatherFogPattern pattern = variants[index].GetFogPattern();
		return (pattern.GetMinFogAmount() + pattern.GetMaxFogAmount()) / 2;
	}

	//------------------------------------------------------------------------------------------------
	protected BaseWeatherManagerEntity GetWeatherManager()
	{
		ChimeraWorld world = GetGame().GetWorld();
		if (!world)
			return null;

		return world.GetTimeAndWeatherManager();
	}

	//------------------------------------------------------------------------------------------------
	override void RestoreToDefault()
	{
		super.RestoreToDefault();

		SCR_ScenarioFrameworkSystem.GetCallQueuePausable().Remove(UpdateFog);
	}
}
