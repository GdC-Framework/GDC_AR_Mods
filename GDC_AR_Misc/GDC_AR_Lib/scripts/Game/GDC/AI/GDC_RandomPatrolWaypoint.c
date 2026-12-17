[EntityEditorProps(category: "GDC/AI", description: "Patrol waypoint: the group walks to random points of a polyline, with a stop at each point, and never completes it")]
class GDC_RandomPatrolWaypointClass : SCR_AIWaypointClass
{
}

//! A group following this waypoint walks to a random point of its zone (Zone Polyline Name),
//! stops there, then picks another point, endlessly, like a Cycle waypoint.
//! Each time the waypoint becomes the group's current one, it puts two waypoints in front of
//! itself: a move to the point (Move Waypoint Prefab) and a Wait there. Once both are done, the
//! waypoint is current again and draws the next point.
//! Points in water or on ground steeper than Max Slope are skipped.
//! Several groups can share one waypoint: each gets its own points.
//! Any waypoint after this one in the group's list is never reached.
//! Without a valid polyline the waypoint behaves as a plain Patrol waypoint (an error is logged).
//! Use the prefab Prefabs/AI/Waypoints/GDC_AIWaypoint_RandomPatrol.et.
class GDC_RandomPatrolWaypoint : SCR_AIWaypoint
{
	[Attribute(desc: "Name of a polyline of the world, with at least 3 points and no crossing sides: the group picks its points inside it (its last point joins the first)", category: "Random Patrol")]
	protected string m_sZonePolylineName;

	[Attribute(defvalue: "100", desc: "Shortest distance from the group to its next point (m), so that the patrol crosses its zone.\nWhen the zone is too small for it, the farthest point found is used", params: "0 5000 1", category: "Random Patrol")]
	protected float m_fMinDistance;

	[Attribute(defvalue: "30", desc: "Steepest ground the group can be sent to (degrees)", params: "5 90 1", category: "Random Patrol")]
	protected float m_fMaxSlope;

	[Attribute(defvalue: "0", desc: "Shortest stop at each point (s)", params: "0 3600 1", category: "Random Patrol")]
	protected float m_fMinWait;

	[Attribute(defvalue: "20", desc: "Longest stop at each point (s). 0 and 0: no stop", params: "0 3600 1", category: "Random Patrol")]
	protected float m_fMaxWait;

	[Attribute(defvalue: "{22A875E30470BD4F}Prefabs/AI/Waypoints/AIWaypoint_Patrol.et", uiwidget: UIWidgets.ResourceNamePicker, desc: "Waypoint used for each move. Patrol makes the group walk, Move makes it run", params: "et", category: "Random Patrol")]
	protected ResourceName m_sMoveWaypointPrefab;

	protected static const ResourceName WAIT_WAYPOINT_PREFAB = "{531EC45063C1F57B}Prefabs/AI/Waypoints/AIWaypoint_Wait.et";
	protected static const int TICK_MS = 2000;
	protected static const float RETRY_DELAY = 10;			//!< s, wait before trying again when no point was usable
	protected static const float MIN_TRAVEL_TIME = 120;		//!< s, shortest time given to reach a point before it is given up
	protected static const float MIN_TRAVEL_SPEED = 0.7;	//!< m/s, slowest pace counted for the give-up time

	protected ref GDC_PatrolZone m_Zone;
	protected bool m_bZoneChecked;
	protected bool m_bWarnedNoPoint;
	protected ref array<ref GDC_RandomPatrolGroup> m_aGroups = {};
	protected bool m_bTicking;
	protected bool m_bDeleting;

	//------------------------------------------------------------------------------------------------
	override SCR_AIWaypointState CreateWaypointState(SCR_AIGroupUtilityComponent groupUtilityComp)
	{
		return new GDC_RandomPatrolWaypointState(groupUtilityComp, this);
	}

	//------------------------------------------------------------------------------------------------
	//! Called when the waypoint becomes the current one of a group: puts the next leg in front of it
	void OnSelectedBy(notnull SCR_AIGroup group)
	{
		if (m_bDeleting || !Replication.IsServer())
			return;

		BaseWorld world = GetWorld();

		if (!m_bZoneChecked)
		{
			m_bZoneChecked = true;
			m_Zone = new GDC_PatrolZone();
			if (!m_Zone.SetPolyline(world, m_sZonePolylineName))
			{
				Print(string.Format("[GDC_RandomPatrolWaypoint] %1: no polyline named '%2' with at least 3 points enclosing an area, the groups walk to the waypoint and complete it", GetName(), m_sZonePolylineName), LogLevel.ERROR);
				m_Zone = null;
			}
		}

		// The group walks to this waypoint and completes it, as with a Patrol waypoint.
		if (!m_Zone)
			return;

		GDC_RandomPatrolGroup data = FindGroup(group);
		if (!data)
		{
			data = new GDC_RandomPatrolGroup();
			data.m_Group = group;
			m_aGroups.Insert(data);
		}

		// The previous leg is over (done or given up): its waypoints are no longer needed.
		RemoveAndDelete(group, data.m_MoveWaypoint);
		RemoveAndDelete(group, data.m_WaitWaypoint);
		data.m_MoveWaypoint = null;
		data.m_WaitWaypoint = null;

		// Members not spawned yet: the group's place stands for them.
		vector from = group.GetOrigin();
		if (group.GetAgentsCount() > 0)
			from = group.GetCenterOfMass();

		vector point;
		float holdingTime = RETRY_DELAY;
		AIWaypoint move;

		if (m_Zone.FindPoint(world, from, m_fMinDistance, m_fMaxSlope, point))
		{
			move = SpawnWaypoint(m_sMoveWaypointPrefab, point);
			if (move)
				holdingTime = Math.RandomFloat(m_fMinWait, m_fMaxWait);
			else
				point = from;	// prefab error already logged: wait, then try again
		}
		else
		{
			point = from;	// wait where the group is, then try again
			if (!m_bWarnedNoPoint)
			{
				m_bWarnedNoPoint = true;
				Print(string.Format("[GDC_RandomPatrolWaypoint] %1: no usable point found in '%2' (water, slope over %3 degrees), trying again every %4 s", GetName(), m_sZonePolylineName, m_fMaxSlope, RETRY_DELAY), LogLevel.WARNING);
			}
		}

		SCR_TimedWaypoint wait;
		if (holdingTime > 0)
		{
			wait = SCR_TimedWaypoint.Cast(SpawnWaypoint(WAIT_WAYPOINT_PREFAB, point));
			if (wait)
				wait.SetHoldingTime(holdingTime);
		}

		// Nothing could be spawned: the group walks to this waypoint and completes it.
		if (!move && !wait)
			return;

		// This waypoint is the current one, so first in the list: the leg goes in front of it.
		// The move first, so that the group does not head for the wait first.
		if (move)
			group.AddWaypointAt(move, 0);

		if (wait)
		{
			if (move)
				group.AddWaypointAt(wait, 1);
			else
				group.AddWaypointAt(wait, 0);
		}

		data.m_MoveWaypoint = move;
		data.m_WaitWaypoint = wait;

		float travelTime = Math.Max(MIN_TRAVEL_TIME, vector.DistanceXZ(from, point) / MIN_TRAVEL_SPEED);
		data.m_fGiveUpTime = world.GetWorldTime() + (travelTime + holdingTime) * 1000;

		if (!m_bTicking)
		{
			m_bTicking = true;
			GetGame().GetCallqueue().CallLater(Tick, TICK_MS, true);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Gives up legs the group cannot finish, and forgets groups that no longer follow this waypoint
	protected void Tick()
	{
		BaseWorld world = GetWorld();
		if (!world)
			return;

		float now = world.GetWorldTime();
		array<AIWaypoint> waypoints = {};

		for (int i = m_aGroups.Count() - 1; i >= 0; i--)
		{
			GDC_RandomPatrolGroup data = m_aGroups[i];
			SCR_AIGroup group = data.m_Group;

			waypoints.Clear();
			if (group)
				group.GetWaypoints(waypoints);

			// Group deleted, or this waypoint taken away from it (Game Master, mission): the leg goes too.
			if (!group || !waypoints.Contains(this))
			{
				RemoveAndDelete(group, data.m_MoveWaypoint);
				RemoveAndDelete(group, data.m_WaitWaypoint);
				m_aGroups.Remove(i);
				continue;
			}

			// Nobody to walk (members not spawned yet, or despawned): the leg waits for them.
			if (group.GetAgentsCount() == 0)
				continue;

			bool legLeft = (data.m_MoveWaypoint && waypoints.Contains(data.m_MoveWaypoint)) || (data.m_WaitWaypoint && waypoints.Contains(data.m_WaitWaypoint));
			if (!legLeft || now < data.m_fGiveUpTime)
				continue;

			// The group cannot reach its point. Removing the leg makes this waypoint current
			// again, which draws another point (OnSelectedBy, which replaces data's waypoints).
			AIWaypoint move = data.m_MoveWaypoint;
			AIWaypoint wait = data.m_WaitWaypoint;
			data.m_MoveWaypoint = null;
			data.m_WaitWaypoint = null;
			RemoveAndDelete(group, wait);
			RemoveAndDelete(group, move);
		}

		if (m_aGroups.IsEmpty())
			StopTick();
	}

	//------------------------------------------------------------------------------------------------
	protected GDC_RandomPatrolGroup FindGroup(SCR_AIGroup group)
	{
		foreach (GDC_RandomPatrolGroup data : m_aGroups)
		{
			if (data.m_Group == group)
				return data;
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	protected AIWaypoint SpawnWaypoint(ResourceName prefab, vector position)
	{
		Resource resource = Resource.Load(prefab);
		if (!resource || !resource.IsValid())
		{
			Print(string.Format("[GDC_RandomPatrolWaypoint] %1: cannot load the waypoint %2", GetName(), prefab), LogLevel.ERROR);
			return null;
		}

		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		params.Transform[3] = position;

		AIWaypoint waypoint = AIWaypoint.Cast(GetGame().SpawnEntityPrefab(resource, GetWorld(), params));
		if (!waypoint)
			Print(string.Format("[GDC_RandomPatrolWaypoint] %1: %2 is not a waypoint", GetName(), prefab), LogLevel.ERROR);

		return waypoint;
	}

	//------------------------------------------------------------------------------------------------
	//! Takes a waypoint of a leg out of the group's list if it is still there, and deletes it a moment later
	//! (the group's events are still running when it is removed).
	protected static void RemoveAndDelete(SCR_AIGroup group, AIWaypoint waypoint)
	{
		if (!waypoint)
			return;

		if (group)
		{
			array<AIWaypoint> waypoints = {};
			group.GetWaypoints(waypoints);
			if (waypoints.Contains(waypoint))
				group.RemoveWaypoint(waypoint);
		}

		GetGame().GetCallqueue().CallLater(GDC_RandomPatrolWaypoint.DeleteLegWaypoint, 1, false, waypoint);
	}

	//------------------------------------------------------------------------------------------------
	protected static void DeleteLegWaypoint(IEntity waypoint)
	{
		if (waypoint)
			SCR_EntityHelper.DeleteEntityAndChildren(waypoint);
	}

	//------------------------------------------------------------------------------------------------
	protected void StopTick()
	{
		m_bTicking = false;

		ArmaReforgerScripted game = GetGame();
		if (game && game.GetCallqueue())
			game.GetCallqueue().Remove(Tick);
	}

	//------------------------------------------------------------------------------------------------
	void ~GDC_RandomPatrolWaypoint()
	{
		// Removing the leg may make this waypoint current again: no new leg then.
		m_bDeleting = true;
		StopTick();

		// Waypoint deleted during the game (Game Master): the groups drop their current leg.
		if (!GetGame() || !GetGame().GetCallqueue())
			return;

		foreach (GDC_RandomPatrolGroup data : m_aGroups)
		{
			RemoveAndDelete(data.m_Group, data.m_WaitWaypoint);
			RemoveAndDelete(data.m_Group, data.m_MoveWaypoint);
		}
	}
}

//! Tells the waypoint when a group selects it
class GDC_RandomPatrolWaypointState : SCR_AIWaypointState
{
	//------------------------------------------------------------------------------------------------
	override void OnSelected()
	{
		super.OnSelected();

		GDC_RandomPatrolWaypoint waypoint = GDC_RandomPatrolWaypoint.Cast(m_Waypoint);
		if (waypoint && m_Utility && m_Utility.m_Owner)
			waypoint.OnSelectedBy(m_Utility.m_Owner);
	}
}

//! One group following a GDC_RandomPatrolWaypoint, and the leg it is on
class GDC_RandomPatrolGroup
{
	SCR_AIGroup m_Group;
	AIWaypoint m_MoveWaypoint;
	AIWaypoint m_WaitWaypoint;
	float m_fGiveUpTime;	//!< world time (ms) after which the leg is given up
}
