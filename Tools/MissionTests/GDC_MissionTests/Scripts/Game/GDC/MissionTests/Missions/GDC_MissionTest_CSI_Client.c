// GDC_MissionTest_CSI_Client.c
// Path in mod: Scripts/Game/GDC/MissionTests/Missions/GDC_MissionTest_CSI_Client.c

//! Client side of the CSI scenario (GDC_MissionTest_CSI.c). The server orders a client to ask for a color team,
//! by one of three paths, then to check what it sees; the client sends its results back to the server, which counts
//! them with its own. Only the owner of a player controller can send CSI's requests, hence the orders.
//! This addon is only loaded by Tools/MissionTests/run_mission_test.ps1: it is never published.

//! How a client asks for a color team.
enum GDC_ECSITestPath
{
	DIRECT,		//!< CSI_RplToAuthorityManager.Owner_UpdatePlayerColorTeam, as the panel does
	GROUP_MENU,	//!< group menu: group tile, player tile, then the color button of the CSI panel
	OWN_MENU	//!< CSI_PlayerSettingsMenu, opened by the CSI key of players who don't lead
}

//------------------------------------------------------------------------------------------------
//! Helpers shared by the server and the clients.
class GDC_CSITest
{
	//------------------------------------------------------------------------------------------------
	static string ColorName(int color)
	{
		return typename.EnumToString(CSI_EColorTeam, color);
	}

	//------------------------------------------------------------------------------------------------
	//! \return name of the CSI panel's button for a color team
	static string ColorButtonName(int color)
	{
		switch (color)
		{
			case CSI_EColorTeam.RED: return "Red";
			case CSI_EColorTeam.BLUE: return "Blue";
			case CSI_EColorTeam.YELLOW: return "Yellow";
			case CSI_EColorTeam.GREEN: return "Green";
		}

		return "None";
	}

	//------------------------------------------------------------------------------------------------
	//! CSI's request bridge of a player controller, found as CSI_RplToAuthorityManager.GetInstance() looks for it
	//! (child of CSI_PlayerControllerManager), else on the controller itself.
	//! \param[out] where how it was found
	static CSI_RplToAuthorityManager FindToAuthority(PlayerController controller, out string where)
	{
		where = "none";
		if (!controller)
			return null;

		CSI_RplToAuthorityManager toAuthority;
		CSI_PlayerControllerManager controllerManager = CSI_PlayerControllerManager.Cast(controller.FindComponent(CSI_PlayerControllerManager));
		if (controllerManager)
			toAuthority = CSI_RplToAuthorityManager.Cast(controllerManager.FindComponent(CSI_RplToAuthorityManager));

		if (toAuthority)
		{
			where = "child of CSI_PlayerControllerManager";
			return toAuthority;
		}

		toAuthority = CSI_RplToAuthorityManager.Cast(controller.FindComponent(CSI_RplToAuthorityManager));
		if (toAuthority)
			where = "on the controller only";

		return toAuthority;
	}

	//------------------------------------------------------------------------------------------------
	//! \return color of a player in this machine's CSI data, -1 without data
	static int GetColor(int playerId)
	{
		CSI_PlayerDataManager dataManager = CSI_PlayerDataManager.GetInstance();
		if (!dataManager)
			return -1;

		CSI_PlayerData data = dataManager.GetPlayerData(playerId);
		if (!data)
			return -1;

		return data.GetColorTeam();
	}

	//------------------------------------------------------------------------------------------------
	//! \return this machine's CSI data: whether the manager exists, and each player's color
	static string DescribeData()
	{
		CSI_PlayerDataManager dataManager = CSI_PlayerDataManager.GetInstance();
		if (!dataManager)
			return "no CSI_PlayerDataManager";

		string entries;
		foreach (PlayerId playerId, CSI_PlayerData data : dataManager.GetPlayerDataMap())
		{
			if (!entries.IsEmpty())
				entries += ", ";

			string color = "null";
			if (data)
				color = ColorName(data.GetColorTeam());

			entries += string.Format("%1 %2", playerId, color);
		}

		if (entries.IsEmpty())
			entries = "none";

		return "CSI data of players: " + entries;
	}

	//------------------------------------------------------------------------------------------------
	static string ColorOrNone(int color)
	{
		if (color < 0)
			return "no CSI data";

		return ColorName(color);
	}

	//------------------------------------------------------------------------------------------------
	//! Collects root and the widgets under it that carry a handler of a type (root's siblings excluded).
	static void FindHandlersUnder(Widget root, typename handlerType, notnull array<ScriptedWidgetEventHandler> outHandlers, notnull array<Widget> outWidgets)
	{
		if (!root)
			return;

		ScriptedWidgetEventHandler handler = root.FindHandler(handlerType);
		if (handler)
		{
			outHandlers.Insert(handler);
			outWidgets.Insert(root);
		}

		FindHandlers(root.GetChildren(), handlerType, outHandlers, outWidgets);
	}

	//------------------------------------------------------------------------------------------------
	//! Collects the widgets from w on (w, its siblings and all their children) that carry a handler of a type.
	static void FindHandlers(Widget w, typename handlerType, notnull array<ScriptedWidgetEventHandler> outHandlers, notnull array<Widget> outWidgets)
	{
		while (w)
		{
			ScriptedWidgetEventHandler handler = w.FindHandler(handlerType);
			if (handler)
			{
				outHandlers.Insert(handler);
				outWidgets.Insert(w);
			}

			FindHandlers(w.GetChildren(), handlerType, outHandlers, outWidgets);
			w = w.GetSibling();
		}
	}
}

//------------------------------------------------------------------------------------------------
//! Client test part: tells the server when this client is ready for orders. It waits up to DATA_WAIT seconds for its
//! own CSI data, then reports what it holds either way: without data, CSI's client drops its requests silently.
class GDC_MissionTestClient_CSI : GDC_MissionTest
{
	protected const float DATA_WAIT = 30;

	protected float m_fConnectedAt = -1;

	//------------------------------------------------------------------------------------------------
	override string GetName()
	{
		return "CSI color teams (client)";
	}

	//------------------------------------------------------------------------------------------------
	override protected void RunStep(int step)
	{
		SCR_PlayerController controller = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (controller && controller.GetPlayerId() > 0)
		{
			if (m_fConnectedAt < 0)
				m_fConnectedAt = Now();

			bool hasOwnData = GDC_CSITest.GetColor(controller.GetPlayerId()) >= 0;
			if (hasOwnData || Now() - m_fConnectedAt > DATA_WAIT)
			{
				string detail = string.Format("own data after %1 s: %2; %3", Math.Round(Now() - m_fConnectedAt), hasOwnData, GDC_CSITest.DescribeData());
				Info(string.Format("Client of player %1 ready (%2)", controller.GetPlayerId(), detail));
				controller.GDC_CSITestReport(false, "READY", true, detail);
				Finish();
				return;
			}
		}

		if (StepElapsed() > 600)
		{
			Check("Client gets a player ID", false, "after 600 s");
			Finish();
			return;
		}

		RepeatStep(1);
	}
}

//------------------------------------------------------------------------------------------------
modded class SCR_PlayerController
{
	protected const float GDC_CSI_MENU_DELAY = 3;	//!< seconds for a menu to build before it is clicked

	// ----- Orders from the server (server side) ---------------------------------------------------

	//------------------------------------------------------------------------------------------------
	//! Orders the owner of this controller to ask for a color team. Server only.
	void GDC_CSITestAsk(GDC_ECSITestPath path, int targetId, int color, string label)
	{
		Rpc(GDC_RpcDo_CSITestAsk, path, targetId, color, label);
	}

	//------------------------------------------------------------------------------------------------
	//! Orders the owner of this controller to check a player's color team in its CSI data. Server only.
	void GDC_CSITestExpect(int targetId, int color, string label)
	{
		Rpc(GDC_RpcDo_CSITestExpect, targetId, color, label);
	}

	//------------------------------------------------------------------------------------------------
	//! Orders the owner of this controller to leave the server cleanly. Server only.
	void GDC_CSITestLeave()
	{
		Rpc(GDC_RpcDo_CSITestLeave);
	}

	// ----- Client side ----------------------------------------------------------------------------

	//------------------------------------------------------------------------------------------------
	//! Sends a result or a note to the server, and prints it in this client's log. Owner only.
	void GDC_CSITestReport(bool isCheck, string name, bool passed, string detail)
	{
		string line = "[GDC_MissionTest] INFO client: " + name;
		if (isCheck)
		{
			if (passed)
				line = "[GDC_MissionTest] INFO client PASS: " + name;
			else
				line = "[GDC_MissionTest] INFO client FAIL: " + name;
		}

		if (!detail.IsEmpty())
			line += " (" + detail + ")";

		Print(line);
		Rpc(GDC_RpcAsk_CSITestReport, isCheck, name, passed, detail);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void GDC_RpcAsk_CSITestReport(bool isCheck, string name, bool passed, string detail)
	{
		GDC_MissionTest_CSI.OnClientReport(GetPlayerId(), isCheck, name, passed, detail);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void GDC_RpcDo_CSITestAsk(GDC_ECSITestPath path, int targetId, int color, string label)
	{
		// What the request depends on, on this client
		string where;
		CSI_RplToAuthorityManager instance = CSI_RplToAuthorityManager.GetInstance();
		CSI_RplToAuthorityManager own = GDC_CSITest.FindToAuthority(this, where);
		string instanceSource = "null";
		if (instance && instance == own)
			instanceSource = "own controller";
		else if (instance)
			instanceSource = "another instance (fallback)";

		GDC_CSITestReport(false, string.Format("%1: asks %2 for player %3 by %4; GetInstance(): %5; bridge %6; seen before: %7", label, GDC_CSITest.ColorName(color), targetId, typename.EnumToString(GDC_ECSITestPath, path), instanceSource, where, GDC_CSITest.ColorOrNone(GDC_CSITest.GetColor(targetId))), true, string.Empty);

		switch (path)
		{
			case GDC_ECSITestPath.DIRECT:
			{
				if (!instance)
				{
					GDC_CSITestReport(true, label + ": CSI request bridge found", false, "GetInstance() is null");
					return;
				}

				instance.Owner_UpdatePlayerColorTeam(targetId, color);
				return;
			}

			case GDC_ECSITestPath.GROUP_MENU:
			{
				GetGame().OpenGroupMenu();
				GetGame().GetCallqueue().CallLater(GDC_CSITestClickGroupMenu, GDC_CSI_MENU_DELAY * 1000, false, targetId, color, label);
				return;
			}

			case GDC_ECSITestPath.OWN_MENU:
			{
				GetGame().GetMenuManager().OpenMenu(ChimeraMenuPreset.CSI_PlayerSettingsMenu, 0, true);
				GetGame().GetCallqueue().CallLater(GDC_CSITestClickOwnMenu, GDC_CSI_MENU_DELAY * 1000, false, color, label);
				return;
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	//! As a group leader does: the own group's tile, the target's player tile, then the color button.
	protected void GDC_CSITestClickGroupMenu(int targetId, int color, string label)
	{
		MenuBase menu = GetGame().GetMenuManager().GetTopMenu();
		if (!menu)
		{
			GDC_CSITestReport(true, label + ": group menu opens", false, "no menu open");
			return;
		}

		Widget root = menu.GetRootWidget();
		SCR_AIGroup group;
		SCR_GroupsManagerComponent groupsManager = SCR_GroupsManagerComponent.GetInstance();
		if (groupsManager)
			group = groupsManager.GetPlayerGroup(GetPlayerId());

		array<ScriptedWidgetEventHandler> handlers = {};
		array<Widget> widgets = {};
		GDC_CSITest.FindHandlersUnder(root, SCR_GroupTileButton, handlers, widgets);
		SCR_GroupTileButton groupTile;
		for (int groupIndex = 0; groupIndex < handlers.Count(); groupIndex++)
		{
			SCR_GroupTileButton groupCandidate = SCR_GroupTileButton.Cast(handlers[groupIndex]);
			if (groupCandidate && group && groupCandidate.GetGroupID() == group.GetGroupID())
			{
				groupTile = groupCandidate;
				groupTile.OnClick(widgets[groupIndex], 0, 0, 0);
				groupTile.RefreshPlayers();
				break;
			}
		}

		handlers.Clear();
		widgets.Clear();
		GDC_CSITest.FindHandlersUnder(root, SCR_PlayerTileButtonComponent, handlers, widgets);
		SCR_PlayerTileButtonComponent playerTile;
		for (int tileIndex = 0; tileIndex < handlers.Count(); tileIndex++)
		{
			SCR_PlayerTileButtonComponent tileCandidate = SCR_PlayerTileButtonComponent.Cast(handlers[tileIndex]);
			if (tileCandidate && tileCandidate.GetTilePlayerID() == targetId)
			{
				playerTile = tileCandidate;
				playerTile.OnClick(widgets[tileIndex], 0, 0, 0);
				break;
			}
		}

		string steps = string.Format("menu %1, own group tile %2, player tiles %3, target's tile %4", menu.Type().ToString(), groupTile != null, handlers.Count(), playerTile != null);
		GDC_CSITestClickColor(menu, root, color, label + ": group menu", steps);
	}

	//------------------------------------------------------------------------------------------------
	//! As a player who doesn't lead does: CSI_PlayerSettingsMenu shows the local player, then the color button.
	protected void GDC_CSITestClickOwnMenu(int color, string label)
	{
		MenuBase menu = GetGame().GetMenuManager().GetTopMenu();
		if (!menu)
		{
			GDC_CSITestReport(true, label + ": CSI player menu opens", false, "no menu open");
			return;
		}

		GDC_CSITestClickColor(menu, menu.GetRootWidget(), color, label + ": CSI player menu", "menu " + menu.Type().ToString());
	}

	//------------------------------------------------------------------------------------------------
	//! Clicks a color button of the CSI panel shown in a menu, then closes the menu.
	protected void GDC_CSITestClickColor(notnull MenuBase menu, Widget root, int color, string label, string steps)
	{
		Widget panel;
		if (root)
			panel = root.FindAnyWidget("PlayersSettings");

		Widget button;
		if (panel)
			button = panel.FindAnyWidget(GDC_CSITest.ColorButtonName(color));

		SCR_ModularButtonComponent buttonComponent;
		if (button)
			buttonComponent = SCR_ModularButtonComponent.FindComponent(button);

		bool panelShown = panel && panel.IsVisible();
		bool enabled = buttonComponent && buttonComponent.GetEnabled();
		steps += string.Format(", panel %1 shown %2, button '%3' %4 enabled %5", panel != null, panelShown, GDC_CSITest.ColorButtonName(color), buttonComponent != null, enabled);

		GDC_CSITestReport(true, label + " reaches the color button", panelShown && buttonComponent != null, steps);
		if (buttonComponent)
			buttonComponent.OnClick(button, 0, 0, 0);

		GetGame().GetCallqueue().CallLater(GDC_CSITestCloseMenu, 2000, false, menu);
	}

	//------------------------------------------------------------------------------------------------
	protected void GDC_CSITestCloseMenu(MenuBase menu)
	{
		if (menu)
			menu.Close();
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void GDC_RpcDo_CSITestExpect(int targetId, int color, string label)
	{
		int seen = GDC_CSITest.GetColor(targetId);
		GDC_CSITestReport(true, string.Format("%1: player %2 seen %3", label, targetId, GDC_CSITest.ColorName(color)), seen == color, GDC_CSITest.ColorOrNone(seen));
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void GDC_RpcDo_CSITestLeave()
	{
		Print("[GDC_MissionTest] INFO client: leaving the server, as ordered");
		GameStateTransitions.RequestGameplayEndTransition();
	}
}
