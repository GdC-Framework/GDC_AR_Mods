#ifdef WORKBENCH
//! Rule of the server configs written by GDC_MMServerModsPlugin (Server Config), also read by GDC's supervision
//! script (Tools/ModSync/mod_supervision.py order).
//! GDC's own is Configs/GDC MM/ServerMods.conf; a group wanting another one creates a config inheriting it in their
//! GDC Mission Maker Local addon and selects it in the plugin settings.
//! Order of a list: terrain, the mission's own mods (each after its pinned dependencies), the base mods with the lobby
//! mods inserted after the first m_iLobbyAfterBase of them, then the mission addon.
[BaseContainerProps(configRoot: true)]
class GDC_MMServerModsConfig
{
	[Attribute("Configs/GDC MM/ServerTemplate.json", desc: "Server config template, path in any loaded addon. The plugin fills its \"scenarioId\" and \"mods\" and keeps everything else (settings of ACE, Coalition VON..., passwords to replace on the server)")]
	string m_sServerTemplate;

	[Attribute(desc: "Base mods: always listed, in this order, after the mission's own mods, without a version (the group keeps them up to date). What they bring (ACE, Coalition VON...) is never listed")]
	ref array<ref GDC_MMServerMod> m_aBase;

	[Attribute(desc: "Lobbies, listed when the mission has an entity of their game mode class")]
	ref array<ref GDC_MMServerModsLobby> m_aLobbies;

	[Attribute("1", desc: "Number of base mods listed before the lobby mods")]
	int m_iLobbyAfterBase;

	[Attribute("1", desc: "Pin the mission's own mods (terrain, vehicles...) at the version loaded in the Workbench")]
	bool m_bPinMissionMods;

	[Attribute("1", desc: "Also list and pin the dependencies of the mission's own mods: a server gives an unlisted dependency its latest version")]
	bool m_bPinDependencies;

	[Attribute(desc: "Mods never pinned, wherever they are listed")]
	ref array<ref GDC_MMServerMod> m_aNeverPinned;

	[Attribute(desc: "Mods never listed (Workbench tools...)")]
	ref array<ref GDC_MMServerMod> m_aExcluded;

	[Attribute(desc: "Mods the rule cannot handle (another lobby...): when the open mission loads one, the plugin writes nothing and shows the reason")]
	ref array<ref GDC_MMServerModsRefused> m_aRefused;

	[Attribute(desc: "Load order constraint: this mod and its modules load before the mods below (ACE)")]
	ref GDC_MMServerMod m_LoadBefore;

	[Attribute(desc: "Mods that must load after the mod above: a mission mod bringing one of them, listed before the base mods, breaks the constraint")]
	ref array<ref GDC_MMServerMod> m_aLoadAfter;

	[Attribute(desc: "Terrain names in the file name, for parent worlds whose file name is not the terrain's usual name (Eden: Everon)")]
	ref array<ref GDC_MMServerModsTerrainAlias> m_aTerrainAliases;
}

//------------------------------------------------------------------------------------------------
[BaseContainerProps(), SCR_BaseContainerCustomTitleField("m_sWorld")]
class GDC_MMServerModsTerrainAlias
{
	[Attribute(desc: "Parent world file name without extension (Eden for worlds/Eden/Eden.ent), any case")]
	string m_sWorld;

	[Attribute(desc: "Name written in the file name")]
	string m_sName;
}

//------------------------------------------------------------------------------------------------
[BaseContainerProps(), SCR_BaseContainerCustomTitleField("m_sName")]
class GDC_MMServerMod
{
	[Attribute(desc: "Workshop GUID of the mod")]
	string m_sModId;

	[Attribute(desc: "Mod name, as written in the list")]
	string m_sName;
}

//------------------------------------------------------------------------------------------------
[BaseContainerProps(), SCR_BaseContainerCustomTitleField("m_sName")]
class GDC_MMServerModsRefused : GDC_MMServerMod
{
	[Attribute(desc: "Why the rule cannot handle a mission loading this mod, and what to do instead (shown to the mission maker)")]
	string m_sReason;
}

//------------------------------------------------------------------------------------------------
[BaseContainerProps(), SCR_BaseContainerCustomTitleField("m_sTag")]
class GDC_MMServerModsLobby
{
	[Attribute(desc: "Prefix of the list file name (RL-<terrain>-<mission>.json)")]
	string m_sTag;

	[Attribute(desc: "Game mode class of the lobby: an entity of the mission inheriting it selects the lobby")]
	string m_sGameModeClass;

	[Attribute(desc: "Mods listed with the version loaded in the Workbench, in this order (PSCore ships with each lobby version)")]
	ref array<ref GDC_MMServerMod> m_aPinned;

	[Attribute(desc: "Mods listed without a version right after the pinned ones")]
	ref array<ref GDC_MMServerMod> m_aUnpinned;
}
#endif
