//! Keeps a vehicle's lights off while AI occupies it.
//! A one-shot light toggle is not enough: the vanilla AI driver (SCR_AIIdleBehavior_Driver) switches the
//! headlights back on every ~2 s in low light while it feels safe. This action forbids every AI occupant
//! to touch lights (vanilla SCR_AICharacterLightInteractionSetting, all behavior causes), now and on each
//! compartment entry, then switches the lights off.
[BaseContainerProps(), SCR_ContainerActionTitle()]
class GDC_ScenarioFrameworkActionKeepLightsOff : SCR_ScenarioFrameworkActionBase
{
	[Attribute(desc: "Target vehicle (optional if the action is attached to the Slot that spawns the vehicle)")]
	ref SCR_ScenarioFrameworkGet m_Getter;

	//------------------------------------------------------------------------------------------------
	override void OnActivate(IEntity object)
	{
		if (!CanActivate())
			return;

		IEntity vehicle;
		if (!ValidateInputEntity(object, m_Getter, vehicle))
			return;

		EventHandlerManagerComponent eventHandler = EventHandlerManagerComponent.Cast(vehicle.FindComponent(EventHandlerManagerComponent));
		if (eventHandler)
			eventHandler.RegisterScriptHandler("OnCompartmentEntered", this, OnCompartmentEntered, true);
		else
			Print(string.Format("GDC_ScenarioFrameworkActionKeepLightsOff: %1 has no EventHandlerManagerComponent, later occupants are not handled.", vehicle), LogLevel.WARNING);

		// Occupants already inside (crew spawned before this action ran)
		SCR_BaseCompartmentManagerComponent compartmentManager = SCR_BaseCompartmentManagerComponent.Cast(vehicle.FindComponent(SCR_BaseCompartmentManagerComponent));
		if (compartmentManager)
		{
			array<IEntity> occupants = {};
			compartmentManager.GetOccupants(occupants);
			foreach (IEntity occupant : occupants)
			{
				ForbidLightInteraction(occupant);
			}
		}

		SwitchLightsOff(vehicle);
	}

	//------------------------------------------------------------------------------------------------
	protected void OnCompartmentEntered(IEntity vehicle, BaseCompartmentManagerComponent manager, IEntity occupant, int managerId, int slotID)
	{
		ForbidLightInteraction(occupant);
		SwitchLightsOff(vehicle);
	}

	//------------------------------------------------------------------------------------------------
	protected void ForbidLightInteraction(IEntity occupant)
	{
		if (!occupant)
			return;

		SCR_AICharacterSettingsComponent settings = SCR_AICharacterSettingsComponent.FindOnControlledEntity(occupant);
		if (!settings) // Player or not an AI character
			return;

		SCR_AICharacterLightInteractionSetting setting = SCR_AICharacterLightInteractionSetting.Create(SCR_EAISettingOrigin.SCENARIO, SCR_EAIBehaviorCause.ALWAYS, false);
		settings.AddCharacterSetting(setting, false, true);
	}

	//------------------------------------------------------------------------------------------------
	protected void SwitchLightsOff(IEntity vehicle)
	{
		if (!vehicle)
			return;

		BaseLightManagerComponent lightManager = BaseLightManagerComponent.Cast(vehicle.FindComponent(BaseLightManagerComponent));
		if (!lightManager)
			return;

		lightManager.SetLightsState(ELightType.Head, false);
		lightManager.SetLightsState(ELightType.HiBeam, false);
		lightManager.SetLightsState(ELightType.Presence, false);
		lightManager.SetLightsState(ELightType.Hazard, false);
		lightManager.SetLightsState(ELightType.SearchLight, false);
	}
}
