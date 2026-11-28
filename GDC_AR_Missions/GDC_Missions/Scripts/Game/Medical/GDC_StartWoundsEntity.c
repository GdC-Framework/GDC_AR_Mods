[EntityEditorProps(category: "GameScripted/GDC", description: "Wounds some players once, when they take control of their characters")]
class GDC_StartWoundsEntityClass : GenericEntityClass
{
}

//! Wounds a fixed number of players once, at the start of the game: the always-wounded prefabs first,
//! then a random draw among the other players.
//! Lobby-neutral: the game start is the moment a first player controls a character of the faction,
//! plus a settle delay so that every player is in. Server only.
//! Each wounded character gets one damaged body part (m_iAlwaysWoundedParts distinct ones for the
//! always-wounded characters), drawn among an arm, the head and the torso
//! (real damage on its hit zones: ACE pain, aiming sway for an arm); never a leg, which would slow
//! the whole column down. m_iBleedingCount of them, drawn at random, also bleed.
//! Head and torso hit zones feed the Health and Resilience hit zones much harder than an arm
//! (head: x3.4 and x2), so they get their own, lighter target health.
class GDC_StartWoundsEntity : GenericEntity
{
	[Attribute("FIA", desc: "Faction of the characters that can be wounded")]
	protected FactionKey m_sFaction;

	[Attribute("3", params: "0 inf", desc: "Number of wounded, whatever the number of players")]
	protected int m_iWoundedCount;

	[Attribute("1", params: "0 inf", desc: "How many of the wounded also bleed")]
	protected int m_iBleedingCount;

	[Attribute("0.5", params: "0.05 1", desc: "Health left on a wounded arm (0 to 1)")]
	protected float m_fArmHealthScaled;

	[Attribute("0.75", params: "0.05 1", desc: "Health left on a wounded head or torso (0 to 1); keep it high: these zones can knock out")]
	protected float m_fCoreHealthScaled;

	[Attribute("2", params: "0 inf", desc: "Delay after the first player takes control, so that every player is in [s] (the lobby hands all characters over at once)")]
	protected int m_iSettleDelay;

	[Attribute(desc: "Character prefabs never wounded (e.g. the medic)", params: "et")]
	protected ref array<ResourceName> m_aExcludedPrefabs;

	[Attribute(desc: "Character prefabs always wounded, counted in the number of wounded (e.g. the pilot)", params: "et")]
	protected ref array<ResourceName> m_aAlwaysWoundedPrefabs;

	[Attribute("2", params: "1 5", desc: "Number of wounded body parts for the always-wounded characters (the others get one)")]
	protected int m_iAlwaysWoundedParts;

	protected static const ref array<ECharacterHitZoneGroup> WOUNDED_GROUPS = {
		ECharacterHitZoneGroup.LEFTARM,
		ECharacterHitZoneGroup.RIGHTARM,
		ECharacterHitZoneGroup.HEAD,
		ECharacterHitZoneGroup.UPPERTORSO,
		ECharacterHitZoneGroup.LOWERTORSO
	};

	protected static const int POLL_PERIOD_MS = 500;

	//------------------------------------------------------------------------------------------------
	void GDC_StartWoundsEntity(IEntitySource src, IEntity parent)
	{
		SetEventMask(EntityEvent.INIT);
	}

	//------------------------------------------------------------------------------------------------
	override void EOnInit(IEntity owner)
	{
		if (!GetGame().InPlayMode() || !Replication.IsServer())
			return;

		GetGame().GetCallqueue().CallLater(WaitForFirstPlayer, POLL_PERIOD_MS, true);
	}

	//------------------------------------------------------------------------------------------------
	void ~GDC_StartWoundsEntity()
	{
		if (GetGame() && GetGame().GetCallqueue())
		{
			GetGame().GetCallqueue().Remove(WaitForFirstPlayer);
			GetGame().GetCallqueue().Remove(WoundPlayers);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void WaitForFirstPlayer()
	{
		array<SCR_ChimeraCharacter> candidates = {};
		if (CollectPlayerCharacters(candidates) == 0)
			return;

		GetGame().GetCallqueue().Remove(WaitForFirstPlayer);
		GetGame().GetCallqueue().CallLater(WoundPlayers, m_iSettleDelay * 1000);
	}

	//------------------------------------------------------------------------------------------------
	//! Fills candidates with the living player characters of the faction that may be wounded.
	//! \return Number of living player characters of the faction, excluded prefabs included
	protected int CollectPlayerCharacters(notnull array<SCR_ChimeraCharacter> candidates)
	{
		candidates.Clear();
		int playerCount;

		array<int> playerIds = {};
		PlayerManager playerManager = GetGame().GetPlayerManager();
		playerManager.GetPlayers(playerIds);
		foreach (int playerId : playerIds)
		{
			SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(playerManager.GetPlayerControlledEntity(playerId));
			if (!character || character.GetDamageManager().IsDestroyed())
				continue;

			FactionAffiliationComponent factionComp = FactionAffiliationComponent.Cast(character.FindComponent(FactionAffiliationComponent));
			if (!factionComp || factionComp.GetAffiliatedFactionKey() != m_sFaction)
				continue;

			playerCount++;

			if (!HasPrefab(character, m_aExcludedPrefabs))
				candidates.Insert(character);
		}

		return playerCount;
	}

	//------------------------------------------------------------------------------------------------
	protected bool HasPrefab(notnull IEntity character, array<ResourceName> prefabs)
	{
		if (!prefabs)
			return false;

		EntityPrefabData prefabData = character.GetPrefabData();
		if (!prefabData)
			return false;

		return prefabs.Contains(prefabData.GetPrefabName());
	}

	//------------------------------------------------------------------------------------------------
	protected void WoundPlayers()
	{
		array<SCR_ChimeraCharacter> candidates = {};
		int playerCount = CollectPlayerCharacters(candidates);

		// Always-wounded characters first, then a random draw among the others
		array<SCR_ChimeraCharacter> others = {};
		array<SCR_ChimeraCharacter> wounded = {};
		foreach (SCR_ChimeraCharacter candidate : candidates)
		{
			if (HasPrefab(candidate, m_aAlwaysWoundedPrefabs))
				wounded.Insert(candidate);
			else
				others.Insert(candidate);
		}

		Shuffle(others);
		foreach (SCR_ChimeraCharacter other : others)
		{
			if (wounded.Count() >= m_iWoundedCount)
				break;

			wounded.Insert(other);
		}

		// Bleeding ones drawn among all the wounded
		Shuffle(wounded);

		Print(string.Format("GDC_StartWoundsEntity: %1 player(s), %2 candidate(s), %3 wounded.", playerCount, candidates.Count(), wounded.Count()), LogLevel.NORMAL);

		foreach (int i, SCR_ChimeraCharacter character : wounded)
		{
			int partCount = 1;
			if (HasPrefab(character, m_aAlwaysWoundedPrefabs))
				partCount = m_iAlwaysWoundedParts;

			WoundCharacter(character, partCount, i < m_iBleedingCount);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Fisher-Yates shuffle
	protected void Shuffle(notnull array<SCR_ChimeraCharacter> characters)
	{
		for (int i = characters.Count() - 1; i > 0; i--)
		{
			characters.SwapItems(i, Math.RandomInt(0, i + 1));
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Wounds partCount distinct body parts of the character; only the first one bleeds, if bleed is set.
	protected void WoundCharacter(notnull SCR_ChimeraCharacter character, int partCount, bool bleed)
	{
		SCR_CharacterDamageManagerComponent damageManager = SCR_CharacterDamageManagerComponent.Cast(character.GetDamageManager());
		if (!damageManager)
			return;

		array<ECharacterHitZoneGroup> groups = {};
		groups.Copy(WOUNDED_GROUPS);
		for (int i = groups.Count() - 1; i > 0; i--)
		{
			groups.SwapItems(i, Math.RandomInt(0, i + 1));
		}

		partCount = Math.Min(partCount, groups.Count());
		Instigator instigator = Instigator.CreateInstigator(character);
		string report;
		for (int i = 0; i < partCount; i++)
		{
			bool bleedHere = bleed && i == 0;
			report += WoundBodyPart(character, damageManager, groups[i], instigator, bleedHere);
		}

		// Overall state, to calibrate the target health values (Resilience low = unconscious)
		array<string> virtualNames = { "Health", "Resilience" };
		foreach (string virtualName : virtualNames)
		{
			HitZone virtualHitZone = damageManager.GetHitZoneByName(virtualName);
			if (virtualHitZone)
				report += string.Format(" | %1=%2", virtualName, virtualHitZone.GetHealthScaled());
		}

		Print(string.Format("GDC_StartWoundsEntity: wounded %1:%2", character, report), LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	//! eturn Report of the wounded hit zones, for the log
	protected string WoundBodyPart(notnull SCR_ChimeraCharacter character, notnull SCR_CharacterDamageManagerComponent damageManager, ECharacterHitZoneGroup group, notnull Instigator instigator, bool bleed)
	{
		float targetHealthScaled = m_fCoreHealthScaled;
		if (group == ECharacterHitZoneGroup.LEFTARM || group == ECharacterHitZoneGroup.RIGHTARM)
			targetHealthScaled = m_fArmHealthScaled;

		array<HitZone> hitZones = {};
		damageManager.GetHitZonesOfGroupFromOwner(group, hitZones);

		// Real damage through HandleDamage (not SetHealth), so that parent hit zones such as ACE pain receive it
		vector hitPosDirNorm[3];
		SCR_CharacterHitZone firstHitZone;
		foreach (HitZone hitZone : hitZones)
		{
			SCR_CharacterHitZone characterHitZone = SCR_CharacterHitZone.Cast(hitZone);
			if (!characterHitZone)
				continue;

			if (!firstHitZone)
				firstHitZone = characterHitZone;

			float damage = characterHitZone.GetHealth() - characterHitZone.GetMaxHealth() * targetHealthScaled;
			if (damage <= 0)
				continue;

			SCR_DamageContext context = new SCR_DamageContext(EDamageType.TRUE, damage, hitPosDirNorm, character, characterHitZone, instigator, null, -1, -1);
			damageManager.HandleDamage(context);
		}

		if (bleed && firstHitZone)
			damageManager.AddBleedingEffectOnHitZone(firstHitZone);

		string bleedText;
		if (bleed)
			bleedText = " bleeding";

		string report = string.Format(" [%1%2]", typename.EnumToString(ECharacterHitZoneGroup, group), bleedText);
		foreach (HitZone hitZone : hitZones)
		{
			report += string.Format(" %1=%2", hitZone.GetName(), hitZone.GetHealthScaled());
		}

		return report;
	}
}
