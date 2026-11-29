[EntityEditorProps(category: "GameScripted/GDC", description: "Sends spawned vehicles to destinations when a TILW flag is set")]
class GDC_VehicleDispatchEntityClass : GenericEntityClass
{
}

//! One destination of a dispatch: the vehicle closest to the target entity gets the waypoints.
[BaseContainerProps(), BaseContainerCustomTitleField("m_sTargetName")]
class GDC_VehicleDispatchDestination
{
	[Attribute("", desc: "Entity the distance is measured to (the closest vehicle is chosen)")]
	string m_sTargetName;

	[Attribute(desc: "Names of the existing waypoints given to the crew, in order; previous waypoints are removed")]
	ref array<string> m_aWaypointNames;
}

//! When a TILW flag is set, sends vehicles spawned by Scenario Framework slots to destinations.
//! For each destination, in order, the closest vehicle not yet dispatched (by any dispatcher), still
//! alive and crewed (its crew has an AI group) gets the destination's waypoints (its driver's group).
//! A destination with no such vehicle stays pending and is tried again every RETRY_PERIOD_MS, until
//! served: the vehicles may not be spawned yet, or their crew not ready yet, when the flag is set.
//! The crew of a dispatched vehicle is kept out of the AI max LOD, so that it drives even far from the players.
//! Several dispatchers can share the same slots: a vehicle is dispatched only once, so the order of
//! their flags does not matter. Server only.
class GDC_VehicleDispatchEntity : GenericEntity
{
	[Attribute("", desc: "TILW flag that triggers the dispatch")]
	protected string m_sFlagName;

	[Attribute(desc: "Names of the Scenario Framework slots that spawn the vehicles")]
	protected ref array<string> m_aSlotNames;

	[Attribute(desc: "Destinations, served in order")]
	protected ref array<ref GDC_VehicleDispatchDestination> m_aDestinations;

	protected static const int RETRY_PERIOD_MS = 5000;

	//! Logs why the vehicles are not available every LOG_EVERY attempts
	protected static const int LOG_EVERY = 12;

	//! Vehicles already dispatched, by all the dispatchers
	protected static ref array<IEntity> s_aDispatched = {};

	protected ref array<GDC_VehicleDispatchDestination> m_aPending = {};
	protected bool m_bStarted;
	protected int m_iAttempts;

	//------------------------------------------------------------------------------------------------
	void GDC_VehicleDispatchEntity(IEntitySource src, IEntity parent)
	{
		SetEventMask(EntityEvent.INIT);
	}

	//------------------------------------------------------------------------------------------------
	override void EOnInit(IEntity owner)
	{
		if (!GetGame().InPlayMode() || !Replication.IsServer())
			return;

		s_aDispatched.Clear();
		GetGame().GetCallqueue().CallLater(WaitForFlag, 2000, true);
	}

	//------------------------------------------------------------------------------------------------
	void ~GDC_VehicleDispatchEntity()
	{
		if (GetGame() && GetGame().GetCallqueue())
		{
			GetGame().GetCallqueue().Remove(WaitForFlag);
			GetGame().GetCallqueue().Remove(Dispatch);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void WaitForFlag()
	{
		TILW_MissionFrameworkEntity framework = TILW_MissionFrameworkEntity.GetInstance();
		if (m_bStarted || !framework || !framework.IsMissionFlag(m_sFlagName))
			return;

		m_bStarted = true;
		GetGame().GetCallqueue().Remove(WaitForFlag);

		foreach (GDC_VehicleDispatchDestination destination : m_aDestinations)
		{
			m_aPending.Insert(destination);
		}

		Dispatch();
		if (!m_aPending.IsEmpty())
			GetGame().GetCallqueue().CallLater(Dispatch, RETRY_PERIOD_MS, true);
	}

	//------------------------------------------------------------------------------------------------
	//! Serves the pending destinations with the available vehicles; stops retrying once all are served.
	protected void Dispatch()
	{
		m_iAttempts++;
		bool logReasons = (m_iAttempts - 1) % LOG_EVERY == 0;
		string reasons;

		array<IEntity> vehicles = {};
		foreach (string slotName : m_aSlotNames)
		{
			string reason;
			IEntity vehicle = GetAvailableVehicle(slotName, reason);
			if (vehicle)
				vehicles.Insert(vehicle);
			else if (logReasons)
				reasons += string.Format("%1 %2; ", slotName, reason);
		}

		for (int i = 0; i < m_aPending.Count(); i++)
		{
			GDC_VehicleDispatchDestination destination = m_aPending[i];
			IEntity target = GetWorld().FindEntityByName(destination.m_sTargetName);
			if (!target)
			{
				Print(string.Format("GDC_VehicleDispatchEntity %1: target '%2' not found, destination dropped.", GetName(), destination.m_sTargetName), LogLevel.ERROR);
				m_aPending.RemoveOrdered(i);
				i--;
				continue;
			}

			IEntity closest;
			float closestDistance = float.MAX;
			foreach (IEntity vehicle : vehicles)
			{
				float distance = vector.Distance(vehicle.GetOrigin(), target.GetOrigin());
				if (distance < closestDistance)
				{
					closest = vehicle;
					closestDistance = distance;
				}
			}

			if (!closest)
				continue;

			vehicles.RemoveItem(closest);
			s_aDispatched.Insert(closest);
			KeepCrewActive(closest);
			TILW_CrewGroup.AssignWaypoints(GetCrewGroup(closest), destination.m_aWaypointNames, true);
			Print(string.Format("GDC_VehicleDispatchEntity %1: %2 sent to '%3' (%4 m, attempt %5).", GetName(), closest, destination.m_sTargetName, Math.Round(closestDistance), m_iAttempts), LogLevel.NORMAL);
			m_aPending.RemoveOrdered(i);
			i--;
		}

		if (m_aPending.IsEmpty())
		{
			GetGame().GetCallqueue().Remove(Dispatch);
			return;
		}

		if (logReasons)
			Print(string.Format("GDC_VehicleDispatchEntity %1: %2 destination(s) waiting for a vehicle (attempt %3): %4", GetName(), m_aPending.Count(), m_iAttempts, reasons), LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[out] reason Why the slot's vehicle cannot be dispatched, for the log
	//! \return Vehicle of the slot if it can be dispatched, null otherwise
	protected IEntity GetAvailableVehicle(string slotName, out string reason)
	{
		IEntity slot = GetWorld().FindEntityByName(slotName);
		if (!slot)
		{
			reason = "slot not found";
			return null;
		}

		SCR_ScenarioFrameworkLayerBase layer = SCR_ScenarioFrameworkLayerBase.Cast(slot.FindComponent(SCR_ScenarioFrameworkLayerBase));
		IEntity vehicle;
		if (layer)
			vehicle = layer.GetSpawnedEntity();

		if (!vehicle)
		{
			reason = "not spawned";
			return null;
		}

		if (s_aDispatched.Contains(vehicle))
		{
			reason = "already dispatched";
			return null;
		}

		SCR_DamageManagerComponent damageManager = SCR_DamageManagerComponent.Cast(vehicle.FindComponent(SCR_DamageManagerComponent));
		if (damageManager && damageManager.IsDestroyed())
		{
			reason = "destroyed";
			return null;
		}

		if (!GetCrewGroup(vehicle))
		{
			reason = string.Format("no crew group (%1 living occupant(s))", CountLivingOccupants(vehicle));
			return null;
		}

		return vehicle;
	}

	//------------------------------------------------------------------------------------------------
	//! \return AI group of the living driver, else of any living occupant; null if the vehicle has no crew
	protected AIGroup GetCrewGroup(notnull IEntity vehicle)
	{
		BaseCompartmentManagerComponent manager = BaseCompartmentManagerComponent.Cast(vehicle.FindComponent(BaseCompartmentManagerComponent));
		if (!manager)
			return null;

		AIGroup anyGroup;
		array<BaseCompartmentSlot> slots = {};
		manager.GetCompartments(slots);
		foreach (BaseCompartmentSlot slot : slots)
		{
			AIGroup group = GetGroup(slot.GetOccupant());
			if (!group)
				continue;

			if (slot.GetType() == ECompartmentType.PILOT)
				return group;

			if (!anyGroup)
				anyGroup = group;
		}

		return anyGroup;
	}

	//------------------------------------------------------------------------------------------------
	//! Keeps the crew AI out of the max LOD, so that the vehicle drives even far from the players
	protected void KeepCrewActive(notnull IEntity vehicle)
	{
		BaseCompartmentManagerComponent manager = BaseCompartmentManagerComponent.Cast(vehicle.FindComponent(BaseCompartmentManagerComponent));
		if (!manager)
			return;

		array<BaseCompartmentSlot> slots = {};
		manager.GetCompartments(slots);
		foreach (BaseCompartmentSlot slot : slots)
		{
			AIGroup group = GetGroup(slot.GetOccupant());
			if (!group)
				continue;

			GDC_AIMaxLOD.Keep(group);
			GDC_AIMaxLOD.Keep(GDC_AIMaxLOD.GetAgent(slot.GetOccupant()));
		}
	}

	//------------------------------------------------------------------------------------------------
	protected int CountLivingOccupants(notnull IEntity vehicle)
	{
		BaseCompartmentManagerComponent manager = BaseCompartmentManagerComponent.Cast(vehicle.FindComponent(BaseCompartmentManagerComponent));
		if (!manager)
			return 0;

		int count;
		array<BaseCompartmentSlot> slots = {};
		manager.GetCompartments(slots);
		foreach (BaseCompartmentSlot slot : slots)
		{
			SCR_ChimeraCharacter occupant = SCR_ChimeraCharacter.Cast(slot.GetOccupant());
			if (occupant && occupant.GetCharacterController() && !occupant.GetCharacterController().IsDead())
				count++;
		}

		return count;
	}

	//------------------------------------------------------------------------------------------------
	protected AIGroup GetGroup(IEntity character)
	{
		SCR_ChimeraCharacter chimera = SCR_ChimeraCharacter.Cast(character);
		if (!chimera || !chimera.GetCharacterController() || chimera.GetCharacterController().IsDead())
			return null;

		AIControlComponent control = AIControlComponent.Cast(chimera.FindComponent(AIControlComponent));
		if (!control || !control.GetControlAIAgent())
			return null;

		return control.GetControlAIAgent().GetParentGroup();
	}
}
