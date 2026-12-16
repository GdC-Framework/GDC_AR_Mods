// GDC_SCR_MapEntity_Markers.c
// Path in mod: Scripts/Game/GDC/Markers/GDC_SCR_MapEntity_Markers.c

//! Draws the areas marked with GDC_MarkerAreaComponent and the GDC_MarkerIconEntity icons on the map.
modded class SCR_MapEntity
{
	protected const ResourceName GDC_AREA_CANVAS_LAYOUT = "{A4D17E3C6B9025F8}UI/layouts/Markers/GDC_MarkerAreaCanvas.layout";

	protected CanvasWidget m_wGDC_AreaCanvas;
	protected ref array<ref CanvasWidgetCommand> m_aGDC_AreaCommands;
	protected bool m_bGDC_IconsShown;

	//------------------------------------------------------------------------------------------------
	//! The areas and icons are created first, so that the markers created when the map opens are on top of them.
	override protected void OnMapOpen(MapConfiguration config)
	{
		GDC_CreateAreaCanvas();
		GDC_CreateIcons();

		TILW_MissionFrameworkEntity framework = TILW_MissionFrameworkEntity.GetInstance();
		if (framework)
			framework.GetOnFlagChanged().Insert(GDC_OnMissionFlagChanged);

		super.OnMapOpen(config);
	}

	//------------------------------------------------------------------------------------------------
	override protected void OnMapClose()
	{
		TILW_MissionFrameworkEntity framework = TILW_MissionFrameworkEntity.GetInstance();
		if (framework)
			framework.GetOnFlagChanged().Remove(GDC_OnMissionFlagChanged);

		if (m_wGDC_AreaCanvas)
			m_wGDC_AreaCanvas.RemoveFromHierarchy();

		m_wGDC_AreaCanvas = null;
		m_aGDC_AreaCommands = null;

		GDC_DeleteIcons();
		super.OnMapClose();
	}

	//------------------------------------------------------------------------------------------------
	override protected void UpdateMap(float timeSlice)
	{
		super.UpdateMap(timeSlice);

		if (m_wGDC_AreaCanvas)
		{
			foreach (GDC_MarkerAreaComponent area : GDC_MarkerAreaComponent.GetShownAreas())
			{
				area.UpdateScreenVertices(this);
			}
		}

		if (m_bGDC_IconsShown)
		{
			foreach (GDC_MarkerIconEntity icon : GDC_MarkerIconEntity.GetShownMarkers())
			{
				icon.UpdateMapWidget(this);
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Shows or hides the areas and icons with a condition flag while the map is open.
	protected void GDC_OnMissionFlagChanged(string flagName, bool isSet)
	{
		if (m_wGDC_AreaCanvas)
			GDC_DrawAreas();

		foreach (GDC_MarkerIconEntity icon : GDC_MarkerIconEntity.GetShownMarkers())
		{
			if (!icon.IsShownToLocalPlayer())
				icon.DeleteMapWidget();
		}

		// icons already on the map are kept as they are
		GDC_CreateIcons();
	}

	//------------------------------------------------------------------------------------------------
	//! The canvas is created even if every area is hidden for now, so that it stays under the other markers.
	protected void GDC_CreateAreaCanvas()
	{
		array<GDC_MarkerAreaComponent> areas = GDC_MarkerAreaComponent.GetShownAreas();
		if (areas.IsEmpty())
			return;

		Widget mapFrame = m_wMapRoot.FindAnyWidget(SCR_MapConstants.MAP_FRAME_NAME);
		if (!mapFrame)
			return;

		m_wGDC_AreaCanvas = CanvasWidget.Cast(GetGame().GetWorkspace().CreateWidgets(GDC_AREA_CANVAS_LAYOUT, mapFrame));
		if (m_wGDC_AreaCanvas)
			GDC_DrawAreas();
	}

	//------------------------------------------------------------------------------------------------
	protected void GDC_DrawAreas()
	{
		array<ref CanvasWidgetCommand> commands = {};
		foreach (GDC_MarkerAreaComponent area : GDC_MarkerAreaComponent.GetShownAreas())
		{
			area.CreateDrawCommands(this, commands);
		}

		// the canvas only keeps a pointer to the array: the previous one is released after the change
		m_wGDC_AreaCanvas.SetDrawCommands(commands);
		m_aGDC_AreaCommands = commands;
	}

	//------------------------------------------------------------------------------------------------
	//! Created after the area canvas, so that the icons are on top of the areas.
	protected void GDC_CreateIcons()
	{
		array<GDC_MarkerIconEntity> icons = GDC_MarkerIconEntity.GetShownMarkers();
		if (icons.IsEmpty())
			return;

		Widget mapFrame = m_wMapRoot.FindAnyWidget(SCR_MapConstants.MAP_FRAME_NAME);
		if (!mapFrame)
			return;

		foreach (GDC_MarkerIconEntity icon : icons)
		{
			icon.CreateMapWidget(this, mapFrame);
		}

		m_bGDC_IconsShown = true;
	}

	//------------------------------------------------------------------------------------------------
	protected void GDC_DeleteIcons()
	{
		if (!m_bGDC_IconsShown)
			return;

		foreach (GDC_MarkerIconEntity icon : GDC_MarkerIconEntity.GetShownMarkers())
		{
			icon.DeleteMapWidget();
		}

		m_bGDC_IconsShown = false;
	}
}
