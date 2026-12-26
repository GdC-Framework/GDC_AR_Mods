# Changelog

Versions publiées sur le Workshop Bohemia, par mod, de la plus récente à la plus ancienne. Le texte de chaque version reprend celui publié sur le Workshop, en anglais : `ADDED`, `FIXED`, `CHANGED`. Les dates sont en UTC.

À compléter à chaque publication. Sont suivis GDC Core, GDC Equipment, GDC AR Lib, GDC Mission Maker Tools, GDC RL-CVON et GDC RL Fixes ; un autre mod s'ajoute ici à sa prochaine publication.

## GDC Core

[Historique sur le Workshop](https://reforger.armaplatform.com/workshop/663710CD8BEB01D4/changelog)

### 2.10.0 - 2026-12-26

- ADDED: ACE Wirecutters. Replacement for Wirecutters 2 (deprecated).

### 2.9.0 - 2026-12-20

- CHANGED: denser contour lines on the map: every 2 m (major every 10 m) at the closest zoom, instead of 20 m, in brown. Override of the base game `Configs/Map/MapFullscreen.conf`, so it also reaches the Reforger Lobby briefing map, which inherits from it.

### 2.8.0 - 2026-12-09

- ADDED: dead players hear the living around their spectator camera. Under Reforger Lobby a dead player keeps his corpse, and Coalition VON cut every voice of a dead listener: he heard nobody until the end of the game. Direct voice only, once the camera has left the body; no radios. Needs Coalition VON 3.2.6 or later.
- FIXED: COALITION Squad Interface color teams work again under Reforger Lobby. The lobby's game mode skips CSI's player registration: no player had CSI data, and clicking a color did nothing. Every player is now registered when connecting, whatever the lobby.

### 2.7.0 - 2026-12-02

- ADDED: every player is registered in Coalition VON when connecting, whatever the lobby. Reforger Lobby's game mode skips this registration, and without it nobody is heard in game. Taken over from GDC RL-CVON; both together register each player only once.

### 2.6.0 - 2026-11-29

- ADDED: weather state "Haze" for missions: thick low fog (fog amount 0.72 to 0.87), light wind, no rain, lasting 6 to 10 hours.

### 2.5.1 - 2026-11-18

- ADDED: dependency OpsTrack (6660ABEECE887CC5), loaded in every GDC mission. Its settings stay on each server (OpsTrackSettings.json in the server profile); without an API key it records nothing.

### 2.5.0 - 2026-11-15

- REMOVED: dependencies No Icon For Uncon, No Weapon Drop Unconscious, FNG GM Budgetless and No Supply System. Their effects are now built into GDC Core.
- ADDED: name tags never show that a player is unconscious, including the role icon of COALITION Squad Interface. The Game Master and spectators still see the real state.
- ADDED: a player who falls unconscious puts his weapon away instead of dropping it. A live grenade in hand is still dropped.
- ADDED: Game Master budgets raised to 100 000 (entities, AI, vehicles, systems).
- ADDED: supplies disabled for every game mode; the repair kit repairs up to 100 %.

### 2.4.0 - 2026-11-11

- REMOVED: Realism Overhaul - AI

### 2.3.2 - 2026-11-06

- Fixed: Project Name

### 2.3.1 - 2026-11-05

- REMOVED : GameMasterFX (5994AD5A9F33BE57), until fix for 1.9 version

## GDC Equipment

[Historique sur le Workshop](https://reforger.armaplatform.com/workshop/663E97A021C36ABF/changelog)

### 1.2.0 - 2026-12-26

- REMOVED: Wirecutters 2 (deprecated).

### 1.1.4 - 2026-11-05

- REMOVED: RHIB (5994614FB5AD35C2) until fixed for 1.9

## GDC AR Lib

[Historique sur le Workshop](https://reforger.armaplatform.com/workshop/690756F509F253EB-GDCARLib/changelog)

### 1.9.1 - 2026-12-20

- REMOVED: Workbench plugin "GDC Import Loading Screens".

### 1.9.0 - 2026-12-18

- ADDED: Scenario Framework trigger condition GDC_CustomTriggerConditionsTilwFlag: the trigger waits for a TILW mission flag to be set (or cleared). Moved from the GDC Missions project, so every mission can use it.

### 1.8.0 - 2026-12-18

- ADDED: hold position waypoint (Prefabs/AI/Waypoints/GDC_AIWaypoint_HoldPosition.et), a Defend waypoint whose soldiers stay inside its radius even under fire: they shoot, change stance and heal, but do not move away. For a trench or a post: one post per soldier inside the radius. The GDC_AIHoldPositionSetting setting can be added to another waypoint.
- ADDED: random patrol waypoint (Prefabs/AI/Waypoints/GDC_AIWaypoint_RandomPatrol.et). The group walks to random points inside a polyline of the world, with a stop at each point, endlessly. Points in water or on steep ground are skipped, and several groups can share one waypoint.
- FIXED: a map area of only 2 points is shown as a line. With "Is Closed" checked (the prefab default), it was not drawn at all.

### 1.7.1 - 2026-12-09

- CHANGED: license set to Arma Public License Share Alike (APL-SA).

### 1.7.0 - 2026-12-09

- REMOVED: the library's own recheck of TILW mission events at the game start (added in 1.5.1). TILW does it itself, provided the lobby is loaded before GDC AR Lib in the server mods (with Reforger Lobby: Reforger Lobby, then GDC RL Fixes, then GDC AR Lib).

### 1.6.0 - 2026-12-01

- REMOVED: dependencies on Reforger Lobby Community and PSCore. The library does not use them and now works with any lobby. Nothing changes for GDC missions: the lobby is part of the modset.

### 1.5.1 - 2026-11-29

- FIXED: TILW mission events that are not pregame events now run at the game start when their condition is already true. Under Reforger Lobby, TILW missed the game start and waited for the next flag change.

### 1.5.0 - 2026-11-22

- ADDED: map icon markers (Prefabs/Markers/GDC_Marker_Icon_*.et), one prefab per icon image set: tactical icons (also hand-drawn), tasks, topographic icons, OPFOR, BLUFOR and INDFOR unit types. Color, size on the screen or in meters, rotation, label, description on hover, factions that see it. They need no lobby addon.

### 1.4.0 - 2026-11-11

- ADDED: Teleport module, optional line on the ground showing the gathering radius (GROUP and ALL_PLAYERS modes). White by default, width and decal material can be set. It follows the terrain only: roads, building floors and tall grass hide it. In the World Editor, the circle is shown while the module is selected.

### 1.3.0 - 2026-11-04

- REMOVED: GDC Loadout Editor. It moves to the new GDC Mission Maker Tools addon, a Workbench-only addon that is never a mission dependency. Missions and prefabs already edited with it are not affected.

### 1.2.1 - 2026-11-01

- ADDED: Teleport module, ALL_PLAYERS mode: a player of the minimum rank set on the module takes along all the players within the radius, whatever their group.
- ADDED: Teleport module, optional change of the game clock during the time skip. The set hour and minutes apply to all players in the world, at the first use of the module only. Players who stay behind don't get the black screen.
- CHANGED: Teleport module attribute m_fGroupRadius renamed m_fRadius. A value customised on an existing module returns to the default 30 m.

### 1.2.0 - 2026-11-01

- ADDED: Teleport module with time skip (Prefabs/Teleport/GDC_Teleport.et). Individual use, or group use where only the group leader triggers it and takes along the players gathered nearby. Options: fade and black screen durations, text, background image, game sound fade.
- ADDED: Map areas (Prefabs/Markers/GDC_Marker_Area.et), a polyline shown on the in-game map with outline and fill. Concave shapes supported. Also used to define fire support target areas.
- CHANGED: Virtual artillery module is now only available during the game phase: hidden from players in preview, briefing and debriefing, and requests are refused by the server.
- CHANGED: Prefab GDC_SupportZone renamed and moved to Prefabs/Markers/GDC_Marker_Area.et (same GUID).

### 1.1.0 - 2026-10-30

- ADDED: virtual artillery module

### 1.0.3 - 2026-10-14

- ADDED: per-slot radio frequencies (CVON) now accept a comma-separated list, one frequency per radio of the same type (e.g. "32000, 31000": 1st radio on the team net, 2nd on the squad net). A single value works as before.
- ADDED: Workbench plugin "GDC Import Loading Screens" (Resource Manager > Plugins), for mission makers.

### 1.0.2 - 2026-10-08

- ADDED: possibility to set radio frequences per slot (CVON)

### 1.0.1 - 2026-09-27

- Fixed another bug

### 1.0.0 - 2026-09-26

- ADDED: GDC Loadout Editor, first version

### 0.0.8 - 2026-09-19

- Added a scripted entity that follows the player closest to a reference.

### 0.0.7 - 2026-09-19

- Artillery fire support component: added a retry attempt if the crewman is not yet in the mortar.

### 0.0.6 - 2026-09-15

- ADDED: Improvements to GDC_ArtilleryFireSupport. Randomized firing order (each shot lands at a random position on the ring, with an increased delay between shots) and the ability to loop fire missions.

### 0.0.4 - 2026-07-15

- Added dependencies to TILW Mission Framework, PS Core and Reforger Lobby CE

### 0.0.3 - 2026-04-06

- Fixes GDC_ArtilleryFireSupport

### 0.0.2 - 2026-04-03

- Small fixes on default values for GDC_ArtilleryFireSupport prefab

### 0.0.1 - 2026-04-03

- Première publication, sans texte de version.

## GDC Mission Maker Tools

[Page sur le Workshop](https://reforger.armaplatform.com/workshop/6AC540B09694CF5F-GDCMissionMakerTools)

### 1.2.4 - not published

- CHANGED: server config template: ACE CPR passive ventilation rate 0.5 (was 0.3).

### 1.2.3 - 2026-12-26

- CHANGED: Server Config no longer writes mod versions.

### 1.2.2 - 2026-12-20

- FIXED: Loadout Editor: disabled inventory entries (`Enabled 0`, an inherited entry a child prefab switched off) are ignored, as the game does. They were counted, which showed a false overflow, and Fix Overflow could move items into them: those items never spawned. On loading, a line in the log gives how many entries are disabled.

### 1.2.1 - 2026-12-17

- CHANGED: Loadout Editor: Add Magazines becomes Manage Magazines. The dialog shows the spare magazines of each weapon and its fields open with them: raise a count to add magazines, lower it to remove the extra ones. Leave the field (Tab) before OK: Workbench only takes a typed number then; the console says when no count changed.
- FIXED: Loadout Editor: Copy To Targets no longer puts items back in the pouches of a vest the target no longer wears (entries often inherited): they are placed again, like Distribute Items.
- FIXED: Loadout Editor: after lines are added or removed in the panel (+ in Worn, Weapons, Equipment or Inventory), a dialog explains why the buttons refuse and what to do. The tool seemed frozen.

### 1.2.0 - 2026-12-17

- FIXED: the mission skeleton sets Disable Time to 0. Reforger Lobby uses this old setting when Hard Freeze Time is 0: skeleton missions still had a 30 s hard freeze at start. Check Mission (rule 4.3) reports a mission whose Disable Time is not 0.
- ADDED: Loadout Editor summary: total weight against the character's limit, weight per part, weight and fill of each worn item. Each container shows a fill bar; OVER CAPACITY and OVERWEIGHT give the excess.
- ADDED: Loadout Editor Fix Overflow button: moves the extra items out of overfull storages, by Distribution Order; what fits nowhere goes to Items To Distribute.
- ADDED: Loadout Editor Add Magazines button: adds spare magazines for each weapon, up to the numbers asked (primary, handgun, others).
- ADDED: Loadout Editor catalog (Search Catalog, Use Picked): lists the prefabs of the loaded addons that fit each slot, like an arsenal, and puts the picked ones on the loadout.
- ADDED: Loadout Editor Copy To Targets: writes the loadout, or some of its parts, to other prefabs, in one Ctrl+Z.
- CHANGED: Loadout Editor: a missing prefab only blocks Apply when it is worn clothing; other missing items are kept and listed in the console. Items aimed at a storage whose file moved in its mod are put back in place by Refresh Containers.
- FIXED: Loadout Editor: gear that only carries pouches (ALICE belt, RHS or Pattern 69 vests) is no longer a storage. The game spawns nothing on it; Check Mission rule 3.9 reports items aimed at it.

### 1.1.0 - 2026-12-09

- ADDED: the MM Markers library includes the GDC AR Lib icon markers.
- ADDED: Check Mission rule 4.11 (warning): under Reforger Lobby, a TILW spawner whose vehicle crew has waypoints spawns it before the game. Reforger Lobby refuses engines before the game: the crew gets out after about 20 s and never gets back in.
- ADDED: Server Config plugin (Plugins > GDC). It writes the server config of the open mission, named `<lobby>-<terrain>-<mission>.json`, in a `_ServerConfigs` folder next to the mission addon's folder (never published with it), from the group's template (GDC's own: ACE and Coalition VON settings, 30 players): it fills the scenario and the mod list. The list starts with the terrain, then the mods the mission uses, pinned at the version loaded in the Workbench with their dependencies, then the GDC base mods, the lobby pair and the mission addon. The rule (template, base mods, lobby, pinning) is a config a group can replace. The Workbench asks once per session to allow the script to read the downloaded addons' versions: answer "Yes to All". A mission loading a mod the rule cannot handle, such as Reforger Lobby Community, gets no config but the reason. User guide: `docs/GDC_ServerConfig.md`.
- ADDED: Check Mission rule 4.12 (error): a TILW Edit Respawn Tickets instruction aims at a faction the game mode does not declare in Faction Respawn Count. TILW loses its tickets and nobody respawns.
- CHANGED: Check Mission rule 3.5 (loadout over its limits) names each problem: the storage, and the volume, weight, slots, or the refused item with its type or its size against the largest size accepted. It only gave the number of problems.
- FIXED: Check Mission rules 5.8 and 5.13 no longer report a flag read inverted ("NOT flag", Invert Term). Such a condition is true until the flag is set: a deliberate way to run an event from the start.
- CHANGED: the mission skeleton targets the original Reforger Lobby and writes the GDC game mode settings: no hard freeze, no automatic switch from briefing to game, unclaimed slots kept, base game group menu kept, chat open. Check Mission (rule 4.3) reports a mission whose game mode differs.
- FIXED: the Loadout Editor button now shows an icon (a suitcase) for every user. Its custom icon was not published, so the button only showed its name.
- REMOVED: Check Mission rule 4.2 (TILW vehicle crew that never spawns): with GDC RL Fixes listed before GDC AR Lib, TILW_VehicleCrewComponent works again under Reforger Lobby. Rule numbers are kept.
- CHANGED: Check Mission rule 2.4 is now a warning, "Discouraged addon loaded". It reports Anarchy Map Markers & Drawings in Reforger Lobby missions: possible incompatibility with Reforger Lobby.

### 1.0.0 - 2026-11-21

- ADDED: Check Mission plugin (Plugins > GDC, Ctrl+Alt+C). It checks the open mission world without changing it: structure, resources and addons, players and loadouts, system settings, TILW mission logic, AI. The report goes to the Log Console, in English or French, with the fix for each finding and a link to its explanation. Blocks and language in Plugins > Settings > Check Mission; list of the checks in the user guide.
- ADDED: the Loadout Editor shows the spare magazines of the primary weapon.

### 0.2.0 - 2026-11-16

- ADDED: Create Mission Skeleton plugin (Plugins > GDC).
- ADDED: the skeleton is described by a config (Configs/GDC MM/MissionSkeleton.conf).
- CHANGED: the plugins moved from Plugins > GDC > Mission Maker to Plugins > GDC.
- CHANGED: the local addon created by Update MM Libraries is now named GDC Mission Maker Local.

### 0.0.1 - 2026-11-04

- Première publication, sans texte de version : bibliothèques MM (« Update MM Libraries ») et GDC Loadout Editor, venu de GDC AR Lib.

## GDC RL-CVON

[Historique sur le Workshop](https://reforger.armaplatform.com/workshop/BCA23F9DDF701E02-GDCRL-CVON/changelog)

### 1.0.0 - 2026-11-22

- Publication en public, sans texte de version. Remplace AFI CVON-RL COMMUNITY Compat (66E2C8C95CD0EF22) dans les listes de mods, après le test avec les joueurs du 22/11/2026 sur Murabat.

### 0.0.1 - 2026-11-19

- Première publication, non listée, sans texte de version, pour le test sur le serveur GDC.

## GDC RL Fixes

[Historique sur le Workshop](https://reforger.armaplatform.com/workshop/67DDBE71BC69D657/changelog)

### 1.0.2 - 2026-12-11

- FIXED: lobby was forced on russian language in workbench

### 1.0.0 - 2026-12-09

- FIXED: opening a world in the World Editor with Reforger Lobby no longer stops on a NULL pointer for groups with "Set all characters playable" ticked, and their members show again in the editor (Reforger Lobby issue #78).
- ADDED: TILW's Reforger Lobby features work with the original Reforger Lobby: respawn tickets, respawn of dead players, removal of open slots, lobby map markers per faction. List this addon with Reforger Lobby, before GDC AR Lib, in the server mods; otherwise the server log says that these TILW features are off.
