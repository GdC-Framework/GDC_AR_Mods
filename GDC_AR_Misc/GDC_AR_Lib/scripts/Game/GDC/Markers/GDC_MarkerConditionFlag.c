// GDC_MarkerConditionFlag.c
// Path in mod: Scripts/Game/GDC/Markers/GDC_MarkerConditionFlag.c

//! Condition flag of the map markers: a TILW mission flag which hides a marker as long as it is not set.
//! TILW replicates its flags, late joiners included: every machine reads them locally.
class GDC_MarkerConditionFlag
{
	//------------------------------------------------------------------------------------------------
	//! \param[in] flagName Condition flag of the marker, empty if it has none: the mission then needs no TILW entity
	//! \param[in] marker Entity of the marker, for the log
	//! \return true if the marker has no condition flag, or if its flag is set
	static bool IsRevealed(string flagName, IEntity marker)
	{
		if (flagName.IsEmpty())
			return true;

		TILW_MissionFrameworkEntity framework = TILW_MissionFrameworkEntity.GetInstance();
		if (!framework)
		{
			Print(string.Format("[GDC_Marker] %1 stays hidden: no TILW_MissionFrameworkEntity in the mission to set its condition flag '%2'.", marker, flagName), LogLevel.WARNING);
			return false;
		}

		return framework.IsMissionFlag(flagName);
	}
}
