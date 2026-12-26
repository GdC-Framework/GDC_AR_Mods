# Server config (GDC Mission Maker Tools)

English | [Français](GDC_ServerConfig.fr.md)

The **Server Config** plugin writes the dedicated server config of the open mission: the group's template, with the mission's scenario and its mod list filled in. Give the file to the server admins: the server then loads exactly the mods the mission needs, in the right order.

## Use

1. Open the mission world, with every mod it uses loaded, and save it.
2. Run **Plugins > GDC > Server Config**.
3. Enter the short mission name used in the file name (the world file name by default), then **Write**.
4. The Workbench asks for permission to run the script (the plugin reads the dependencies of the downloaded mods): answer **Yes to All**.
5. Read the summary: the file written, each mod and why it is listed, the changes from the previous file, and the warnings.

Run it again whenever the mission's mods change, or before sending the mission to the server admins: the summary shows what changed.

## The file

`[RL-]<terrain>-<short name>.json`, for example `RL-Kolguyev-Ca_Flume.json`. `RL-` marks a Reforger Lobby mission. The terrain is the name of the parent world (Eden is written Everon, Cain Kolguyev).

It goes in a `_ServerConfigs` folder next to the mission addon's folder, under the world's path without `worlds/`. For the world `worlds/tanin69/Ca Flume/Ca_Flume.ent` of the addon `GDC_AR_Missions/GDC_Missions`: `GDC_AR_Missions/_ServerConfigs/tanin69/Ca Flume/`. This folder is outside the addon: it is never published with the mission.

The plugin fills two fields of the template:

- `scenarioId`: the mission header (`.conf`) pointing to the world;
- `mods`: the mod list.

Everything else comes as is from the template (`Configs/GDC MM/ServerTemplate.json`): ACE and Coalition VON settings, view distances, number of players (30, indicative). `<RCON_PASSWORD>`, `<GAME_PASSWORD>` and `<ADMIN_PASSWORD>` are placeholders: the real passwords stay on the server.

## The mod list

| Order | Mods |
|---|---|
| 1 | The terrain |
| 2 | The mission's own mods (vehicles, buildings...) |
| 3 | GDC Core |
| 4 | PSCore and Reforger Lobby |
| 5 | GDC RL Fixes, GDC AR Lib, GDC Equipment |
| 6 | The mission addon |

- **The mission's own mods** are the mods providing what the mission uses: prefabs of its entities, resources in their properties, files of the mission addon. A mod already brought by another listed mod is not listed.
- **No version is written**: the server loads the latest version of every mod, like your Workbench once it is up to date. Test the mission shortly before each session, the first time as well as when you play it again.
- **If an update breaks a mission**: add `"version": "<last good version>"` to that mod in the server config, and remove it once the problem is fixed. A server gives an unlisted dependency its latest version, even when the mod that needs it has a fixed one: list the dependency too if needed.
- **What the base mods bring** (ACE, Coalition VON, TILW...) is never listed: the group keeps it up to date.

## Messages

**Errors** (nothing is written):

- *open the mission world and save it first*: the world was never saved.
- *the mission addon is not a project on this computer*: the mission comes from a downloaded mod. Open it from its project.
- *the mission loads Reforger Lobby Community*: the plugin only writes configs for Reforger Lobby. Keep the current server config of the mission, or move the mission to Reforger Lobby.

**Warnings** (the file is written, check it):

- *no mission header (.conf) points to this world*: `scenarioId` stays `<SCENARIO_ID>`. Create the mission header, then run the plugin again.
- *resource(s) found in no loaded addon*: a mod the mission uses is not loaded, so it is missing from the list. Run Check Mission, load the mod, run the plugin again.
- *no published version found* (only with a rule that pins mods): the mod is a local project, not a downloaded one. It is listed without a version.
- *... brings ..., which then loads before ACE All in One*: a mission mod brings Coalition VON or Reforger Lobby before ACE. Tell the group's admins.

## Mission dependencies

Do not give your mission addon hard dependencies, terrain included: the server list brings each mission's mods, in the right order. A hard dependency of an addon holding several missions is loaded with every one of them. Only an addon made for a single terrain may declare that terrain.

## Known limit

A mod that only brings scripts (an entity or component class, without a prefab or another resource) is not detected. At GDC, these classes come from the base mods: TILW through GDC AR Lib, Coalition VON through GDC Core. If your mission uses another one, check that it is in the list.

## Your own rule

The rule is a config: GDC's is `Configs/GDC MM/ServerMods.conf`, read-only like the whole addon. It sets the template, the base mods, the lobbies, what is pinned (nothing at GDC), the mods never listed or refused, the load order constraint (ACE) and the terrain names. To change it:

1. In the Resource Browser, right-click on `ServerMods.conf` > **Create Inherited File**, in your **GDC Mission Maker Local** addon (created by [Update MM Libraries](GDC_MMLibraries.md), never published).
2. Change only what you need. Each field is described in the editor. For another template, copy `ServerTemplate.json` into the same addon and point the rule to it.
3. Select the new config in **Plugins > Settings > Server Config**.
