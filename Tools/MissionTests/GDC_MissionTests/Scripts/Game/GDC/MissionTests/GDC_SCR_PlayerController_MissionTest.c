// GDC_SCR_PlayerController_MissionTest.c
// Path in mod: Scripts/Game/GDC/MissionTests/GDC_SCR_PlayerController_MissionTest.c

//! Test-only orders sent by the server to the machine that owns a player's character: only the owner can
//! move it or seat it in a vehicle. For missions without a GDC teleport module.
//! This addon is only loaded by Tools/MissionTests/run_mission_test.ps1: it is never published.
modded class SCR_PlayerController
{
	//------------------------------------------------------------------------------------------------
	//! Moves the player owning this controller. Server only.
	void GDC_TestMove(vector position)
	{
		Rpc(GDC_RpcDo_TestMove, position);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void GDC_RpcDo_TestMove(vector position)
	{
		SCR_Global.TeleportPlayer(GetPlayerId(), position);
	}

	//------------------------------------------------------------------------------------------------
	//! Seats the player owning this controller in any free seat of a vehicle. Server only.
	void GDC_TestGetIn(IEntity vehicle)
	{
		RplComponent rpl = RplComponent.Cast(vehicle.FindComponent(RplComponent));
		if (rpl)
			Rpc(GDC_RpcDo_TestGetIn, rpl.Id());
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void GDC_RpcDo_TestGetIn(RplId vehicleId)
	{
		RplComponent rpl = RplComponent.Cast(Replication.FindItem(vehicleId));
		IEntity character = GetControlledEntity();
		if (!rpl || !character)
			return;

		SCR_CompartmentAccessComponent access = SCR_CompartmentAccessComponent.Cast(character.FindComponent(SCR_CompartmentAccessComponent));
		if (access)
			access.MoveInVehicleAny(rpl.GetEntity());
	}

	// Server side: last shot count reported by the owner
	protected int m_iGDC_TestShotsReported;

	//------------------------------------------------------------------------------------------------
	//! Makes the player owning this controller face a position and fire (see SCR_CharacterControllerComponent
	//! .GDC_SetTestFire), or stop firing. The owner reports its shot count every second. Server only.
	void GDC_TestFire(vector target, bool fire)
	{
		Rpc(GDC_RpcDo_TestFire, target, fire);
	}

	//------------------------------------------------------------------------------------------------
	//! \return Shots fired by the player, as last reported by its machine. Server only.
	int GDC_GetTestShots()
	{
		return m_iGDC_TestShotsReported;
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void GDC_RpcDo_TestFire(vector target, bool fire)
	{
		IEntity character = GetControlledEntity();
		if (!character)
			return;

		SCR_CharacterControllerComponent controller = SCR_CharacterControllerComponent.Cast(character.FindComponent(SCR_CharacterControllerComponent));
		if (!controller)
			return;

		if (fire)
		{
			vector direction = vector.Direction(character.GetOrigin(), target);
			controller.SetHeadingAngle(direction.ToYaw() * Math.DEG2RAD, true);
		}

		controller.GDC_SetTestFire(fire);
		GetGame().GetCallqueue().Remove(GDC_ReportTestShots);
		if (fire)
			GetGame().GetCallqueue().CallLater(GDC_ReportTestShots, 1000, true);
		else
			GDC_ReportTestShots();
	}

	//------------------------------------------------------------------------------------------------
	//! Owner side: sends the shot count to the server.
	protected void GDC_ReportTestShots()
	{
		IEntity character = GetControlledEntity();
		if (!character)
			return;

		SCR_CharacterControllerComponent controller = SCR_CharacterControllerComponent.Cast(character.FindComponent(SCR_CharacterControllerComponent));
		if (controller)
			Rpc(GDC_RpcAsk_ReportTestShots, controller.GDC_GetTestShots());
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void GDC_RpcAsk_ReportTestShots(int shots)
	{
		m_iGDC_TestShotsReported = shots;
	}

	//------------------------------------------------------------------------------------------------
	//! Places the current camera of the player owning this controller (a spectator camera, say) a few metres
	//! south of a position, looking north. Works with any manual camera, whatever the lobby. Server only.
	void GDC_TestMoveCamera(vector position)
	{
		Rpc(GDC_RpcDo_TestMoveCamera, position);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void GDC_RpcDo_TestMoveCamera(vector position)
	{
		CameraBase camera = GetGame().GetCameraManager().CurrentCamera();
		if (!camera)
			return;

		vector mat[4];
		Math3D.MatrixIdentity4(mat);
		mat[3] = position + "0 2 -5";
		camera.SetTransform(mat);

		SCR_ManualCamera manual = SCR_ManualCamera.Cast(camera);
		if (manual)
			manual.SetDirty(true);
	}
}
