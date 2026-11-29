[EntityEditorProps(category: "GameScripted/GDC", description: "Sets a TILW flag when a share of a faction's players is dead")]
class GDC_PlayersLostFlagEntityClass : GenericEntityClass
{
}

//! Sets a TILW flag once, when the living players of a faction fall to (1 - m_fLostRatio) of the most
//! that were alive at the same time. Server only, lobby-neutral (counts the characters players control).
//! Why not TILW_FactionPlayersKilledFlag: TILW recounts only when a player spawns or is deleted, not when
//! one dies (its OnPlayerKilled listener is commented out). The game offers no event that counts the
//! living players either: polled every m_fPeriod seconds. To replace by an event when the game offers one.
class GDC_PlayersLostFlagEntity : GenericEntity
{
	[Attribute("", desc: "TILW flag set when the share is lost")]
	protected string m_sFlagName;

	[Attribute("FIA", desc: "Faction of the players counted")]
	protected FactionKey m_sFaction;

	[Attribute("0.5", params: "0.01 1", desc: "Share of the players that must be dead (0.5: half of the most that were alive)")]
	protected float m_fLostRatio;

	[Attribute("5", params: "1 inf", desc: "How often the living players are counted [s]")]
	protected float m_fPeriod;

	protected int m_iMaxAlive;

	//------------------------------------------------------------------------------------------------
	void GDC_PlayersLostFlagEntity(IEntitySource src, IEntity parent)
	{
		SetEventMask(EntityEvent.INIT);
	}

	//------------------------------------------------------------------------------------------------
	override void EOnInit(IEntity owner)
	{
		if (!GetGame().InPlayMode() || !Replication.IsServer())
			return;

		if (m_sFlagName.IsEmpty())
		{
			Print(string.Format("GDC_PlayersLostFlagEntity %1: no flag name, disabled.", GetName()), LogLevel.ERROR);
			return;
		}

		GetGame().GetCallqueue().CallLater(Count, m_fPeriod * 1000, true);
	}

	//------------------------------------------------------------------------------------------------
	void ~GDC_PlayersLostFlagEntity()
	{
		if (GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().Remove(Count);
	}

	//------------------------------------------------------------------------------------------------
	protected void Count()
	{
		int alive = CountAlivePlayers();
		m_iMaxAlive = Math.Max(m_iMaxAlive, alive);
		if (m_iMaxAlive == 0 || alive > m_iMaxAlive * (1 - m_fLostRatio))
			return;

		GetGame().GetCallqueue().Remove(Count);
		Print(string.Format("GDC_PlayersLostFlagEntity %1: %2 of %3 %4 players alive, setting flag %5.", GetName(), alive, m_iMaxAlive, m_sFaction, m_sFlagName), LogLevel.NORMAL);

		TILW_MissionFrameworkEntity framework = TILW_MissionFrameworkEntity.GetInstance();
		if (framework)
			framework.AdjustMissionFlag(m_sFlagName, true);
	}

	//------------------------------------------------------------------------------------------------
	//! \return Players controlling a living character of the faction (unconscious ones count as alive)
	protected int CountAlivePlayers()
	{
		int count;
		array<int> playerIds = {};
		PlayerManager playerManager = GetGame().GetPlayerManager();
		playerManager.GetPlayers(playerIds);
		foreach (int playerId : playerIds)
		{
			SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(playerManager.GetPlayerControlledEntity(playerId));
			if (!character || !character.GetCharacterController() || character.GetCharacterController().IsDead())
				continue;

			FactionAffiliationComponent factionComp = FactionAffiliationComponent.Cast(character.FindComponent(FactionAffiliationComponent));
			if (factionComp && factionComp.GetAffiliatedFactionKey() == m_sFaction)
				count++;
		}

		return count;
	}
}
