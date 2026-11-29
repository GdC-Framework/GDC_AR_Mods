//! Read access to the TILW crew config, for GDC_ScenarioFrameworkActionSpawnCrew which spawns the crew itself.
//! The container attributes are repeated from TILW: without them the configs no longer load from the layers.
[BaseContainerProps(configRoot: true), BaseContainerCustomStringTitleField("Crew Config")]
modded class TILW_CrewConfig
{
	//------------------------------------------------------------------------------------------------
	array<ref TILW_CrewGroup> GDC_GetCrewGroups()
	{
		return m_crewGroups;
	}
}

[BaseContainerProps(), BaseContainerCustomStringTitleField("Group")]
modded class TILW_CrewGroup
{
	//------------------------------------------------------------------------------------------------
	array<ref TILW_CrewStation> GDC_GetCrewStations()
	{
		return m_crewStations;
	}

	//------------------------------------------------------------------------------------------------
	bool GDC_IsEnabled()
	{
		return m_enabled;
	}

	//------------------------------------------------------------------------------------------------
	float GDC_GetWaypointDelay()
	{
		return m_waypointDelay;
	}
}

[BaseContainerProps(), BaseContainerCustomStringTitleField("Station")]
modded class TILW_CrewStation
{
	//------------------------------------------------------------------------------------------------
	bool GDC_IsEnabled()
	{
		return m_enabled;
	}

	//------------------------------------------------------------------------------------------------
	array<ResourceName> GDC_GetCharacters()
	{
		return m_characters;
	}

	//------------------------------------------------------------------------------------------------
	BaseCompartmentSlot GDC_GetNextSlot(array<BaseCompartmentSlot> slots)
	{
		return GetNextSlot(slots);
	}
}
