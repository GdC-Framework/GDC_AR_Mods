//! Keeps AI agents out of the max LOD, where the AI is deactivated (no player nearby).
//! Same pattern as SCR_ResupplyTaskSolver.PreventMaxLOD.
class GDC_AIMaxLOD
{
	protected static ref array<AIAgent> s_aKept = {};

	//------------------------------------------------------------------------------------------------
	//! Brings the agent out of the max LOD if it is there, and keeps it out until Allow
	static void Prevent(AIAgent agent)
	{
		if (!agent)
			return;

		if (agent.GetLOD() == AIAgent.GetMaxLOD())
			agent.SetLOD(AIAgent.GetMaxLOD() - 1);

		agent.PreventMaxLOD();
	}

	//------------------------------------------------------------------------------------------------
	//! Allows the max LOD again, unless the agent must be kept active (Keep)
	static void Allow(AIAgent agent)
	{
		if (agent && !s_aKept.Contains(agent))
			agent.AllowMaxLOD();
	}

	//------------------------------------------------------------------------------------------------
	//! Keeps the agent out of the max LOD for good: Allow no longer applies to it
	static void Keep(AIAgent agent)
	{
		if (!agent)
			return;

		if (!s_aKept.Contains(agent))
			s_aKept.Insert(agent);

		Prevent(agent);
	}

	//------------------------------------------------------------------------------------------------
	//! \return AI agent controlling the character, null if none
	static AIAgent GetAgent(IEntity character)
	{
		if (!character)
			return null;

		AIControlComponent control = AIControlComponent.Cast(character.FindComponent(AIControlComponent));
		if (!control)
			return null;

		return control.GetControlAIAgent();
	}
}

//! A spawned crew member and the seat it must sit in.
class GDC_CrewSeat
{
	IEntity m_Character;
	BaseCompartmentSlot m_Slot;

	//------------------------------------------------------------------------------------------------
	void GDC_CrewSeat(IEntity character, BaseCompartmentSlot slot)
	{
		m_Character = character;
		m_Slot = slot;
	}
}

//! Spawns a TILW crew config into a vehicle.
//! Bridge between the Scenario Framework (which has no crew feature) and TILW_CrewConfig.
//! Spawns the crew itself, with the same rules as TILW_CrewConfig.SpawnCrew, so that it knows the spawned
//! characters: far from the players their AI is deactivated (max LOD) and the vanilla get-in never
//! completes. The crew is kept out of the max LOD until everyone sits in its seat (the get-in is asked
//! again every second), then the max LOD is allowed again.
//! Does not depend on TILW_Lobby (TILW_VehicleCrewComponent does, and stays inactive under Reforger Lobby).
[BaseContainerProps(), SCR_ContainerActionTitle()]
class GDC_ScenarioFrameworkActionSpawnCrew : SCR_ScenarioFrameworkActionBase
{
	[Attribute(desc: "Target vehicle (optional if the action is attached to the Slot that spawns the vehicle)")]
	ref SCR_ScenarioFrameworkGet m_Getter;

	[Attribute(desc: "Crew to spawn in the vehicle (same config as a TILW Prefab Spawner)")]
	ref TILW_CrewConfig m_CrewConfig;

	protected static const int BOARDING_CHECK_MS = 1000;
	protected static const int BOARDING_MAX_ATTEMPTS = 10;

	protected ref array<ref GDC_CrewSeat> m_aSeats = {};
	protected IEntity m_Vehicle;
	protected int m_iBoardingAttempts;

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

		m_Vehicle = entity;
		SpawnCrew(compartmentManager);

		m_iBoardingAttempts = 0;
		GetGame().GetCallqueue().CallLater(CheckBoarding, BOARDING_CHECK_MS, true);
	}

	//------------------------------------------------------------------------------------------------
	//! Same rules as TILW_CrewConfig.SpawnCrew / TILW_CrewStation.ProcessSlot
	protected void SpawnCrew(SCR_BaseCompartmentManagerComponent compartmentManager)
	{
		array<BaseCompartmentSlot> slots = {};
		compartmentManager.GetCompartments(slots);

		foreach (TILW_CrewGroup crewGroup : m_CrewConfig.GDC_GetCrewGroups())
		{
			if (!crewGroup.GDC_IsEnabled())
				continue;

			AIGroup aiGroup;
			foreach (TILW_CrewStation station : crewGroup.GDC_GetCrewStations())
			{
				if (station.GDC_IsEnabled())
					aiGroup = SpawnStation(crewGroup, station, slots, aiGroup);
			}

			GetGame().GetCallqueue().CallLater(TILW_CrewGroup.AssignWaypoints, crewGroup.GDC_GetWaypointDelay() * 1000, false, aiGroup, crewGroup.m_waypointNames, false, true);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! \return Group of the crew group, created by the first character spawned in it
	protected AIGroup SpawnStation(TILW_CrewGroup crewGroup, TILW_CrewStation station, array<BaseCompartmentSlot> slots, AIGroup aiGroup)
	{
		array<ResourceName> characters = station.GDC_GetCharacters();
		int characterIndex = -1;
		while (true)
		{
			characterIndex++;
			BaseCompartmentSlot slot = station.GDC_GetNextSlot(slots);
			if (!slot || (!characters.IsEmpty() && characterIndex > characters.Count() - 1))
				return aiGroup;

			slots.RemoveItemOrdered(slot);

			AIGroup group = aiGroup;
			bool spawnIdle = slot.GetType() == ECompartmentType.TURRET && m_CrewConfig.m_useIdleGroups && !crewGroup.m_waypointNames.IsEmpty();
			if (spawnIdle)
			{
				group = null;
			}
			else if (!group && crewGroup.m_entityName != "")
			{
				IEntity named = GetGame().GetWorld().FindEntityByName(crewGroup.m_entityName);
				if (named)
					group = SCR_AIGroup.Cast(named);
			}

			// An empty resource leaves the seat empty
			IEntity character;
			if (characters.IsEmpty())
				character = slot.SpawnDefaultCharacterInCompartment(group);
			else if (characters[characterIndex] != "")
				character = slot.SpawnCharacterInCompartment(characters[characterIndex], group);

			if (!character)
				continue;

			m_aSeats.Insert(new GDC_CrewSeat(character, slot));
			GDC_AIMaxLOD.Prevent(GDC_AIMaxLOD.GetAgent(character));
			GDC_AIMaxLOD.Prevent(group);

			if (m_CrewConfig.m_noTurretDismount && slot.GetType() == ECompartmentType.TURRET)
			{
				SCR_AICombatComponent combat = SCR_AICombatComponent.Cast(character.FindComponent(SCR_AICombatComponent));
				if (combat)
					combat.m_neverDismountTurret = true;
			}

			if (!aiGroup && group && !spawnIdle)
			{
				if (crewGroup.m_entityName != "")
					group.SetName(crewGroup.m_entityName);

				SCR_AIGroup scriptedGroup = SCR_AIGroup.Cast(group);
				if (scriptedGroup && crewGroup.m_displayName != "")
					scriptedGroup.SetCustomName(crewGroup.m_displayName, 0);

				aiGroup = group;
			}
		}

		return aiGroup;
	}

	//------------------------------------------------------------------------------------------------
	//! Asks the get-in again for the crew members not in their seat; allows the max LOD once all are seated.
	protected void CheckBoarding()
	{
		m_iBoardingAttempts++;
		int waiting;
		foreach (GDC_CrewSeat seat : m_aSeats)
		{
			SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(seat.m_Character);
			if (!character || !character.GetCharacterController() || character.GetCharacterController().IsDead())
				continue;

			CompartmentAccessComponent access = character.GetCompartmentAccessComponent();
			if (!access || access.IsInCompartment())
				continue;

			waiting++;
			if (!access.IsGettingIn() && seat.m_Slot && !seat.m_Slot.GetOccupant())
				access.GetInVehicle(seat.m_Slot.GetOwner(), seat.m_Slot, true, -1, ECloseDoorAfterActions.INVALID, false);
		}

		if (waiting > 0 && m_iBoardingAttempts < BOARDING_MAX_ATTEMPTS)
			return;

		GetGame().GetCallqueue().Remove(CheckBoarding);
		if (waiting > 0)
			Print(string.Format("GDC_ScenarioFrameworkActionSpawnCrew: %1 of %2 crew member(s) still not seated in %3 after %4 s.", waiting, m_aSeats.Count(), m_Vehicle, m_iBoardingAttempts), LogLevel.WARNING);
		else
			Print(string.Format("GDC_ScenarioFrameworkActionSpawnCrew: crew of %1 seated in %2 (check %3).", m_aSeats.Count(), m_Vehicle, m_iBoardingAttempts), LogLevel.NORMAL);

		foreach (GDC_CrewSeat seat : m_aSeats)
		{
			AIAgent agent = GDC_AIMaxLOD.GetAgent(seat.m_Character);
			GDC_AIMaxLOD.Allow(agent);
			if (agent)
				GDC_AIMaxLOD.Allow(agent.GetParentGroup());
		}

		m_aSeats.Clear();
	}
}
