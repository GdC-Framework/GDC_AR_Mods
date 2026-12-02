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
