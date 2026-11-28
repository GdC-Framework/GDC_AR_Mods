//! Spawns a TILW crew config into a vehicle.
//! Bridge between the Scenario Framework (which has no crew feature) and TILW_CrewConfig.
//! Calls TILW_CrewConfig.SpawnCrew directly, like TILW_PrefabSpawnerEntity does, so it does not
//! depend on TILW_Lobby (TILW_VehicleCrewComponent does, and stays inactive under Reforger Lobby).
[BaseContainerProps(), SCR_ContainerActionTitle()]
class GDC_ScenarioFrameworkActionSpawnCrew : SCR_ScenarioFrameworkActionBase
{
	[Attribute(desc: "Target vehicle (optional if the action is attached to the Slot that spawns the vehicle)")]
	ref SCR_ScenarioFrameworkGet m_Getter;

	[Attribute(desc: "Crew to spawn in the vehicle (same config as a TILW Prefab Spawner)")]
	ref TILW_CrewConfig m_CrewConfig;

	//------------------------------------------------------------------------------------------------
	override void OnActivate(IEntity object)
	{
		if (!CanActivate())
			return;

		if (!m_CrewConfig)
		{
			Print(string.Format("GDC_ScenarioFrameworkActionSpawnCrew: no crew config set on %1.", object), LogLevel.ERROR);
			return;
		}

		IEntity entity;
		if (!ValidateInputEntity(object, m_Getter, entity))
			return;

		SCR_BaseCompartmentManagerComponent compartmentManager = SCR_BaseCompartmentManagerComponent.Cast(entity.FindComponent(SCR_BaseCompartmentManagerComponent));
		if (!compartmentManager)
		{
			Print(string.Format("GDC_ScenarioFrameworkActionSpawnCrew: %1 has no compartments.", entity), LogLevel.ERROR);
			return;
		}

		GetGame().GetCallqueue().Call(m_CrewConfig.SpawnCrew, compartmentManager);
	}
}
