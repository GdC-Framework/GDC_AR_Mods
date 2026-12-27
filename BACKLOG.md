# Backlog

Work to do on the mods and the shared tools, in no particular order. A finished item is removed from here; once published, it goes to the [changelog](CHANGELOG.md).

In their own repository: [GDC Core](https://github.com/GdC-Framework/GDC_Core/blob/main/BACKLOG.md), [GDC AR Lib](https://github.com/GdC-Framework/GDC_AR_Lib/blob/main/BACKLOG.md) and [GDC Mission Maker Tools](https://github.com/GdC-Framework/GDC_MM_Tools/blob/main/BACKLOG.md).

## Repository split

Finished on 2026-12-27. **Rule: one mod published on the Workshop = one repository**, with its own changelog and backlog.

- In GdC-Framework, review required on `main` (administrators can bypass it): [GDC_Core](https://github.com/GdC-Framework/GDC_Core), [GDC_Equipment](https://github.com/GdC-Framework/GDC_Equipment), [GDC_RL_Fixes](https://github.com/GdC-Framework/GDC_RL_Fixes), [GDC_RL_CVON](https://github.com/GdC-Framework/GDC_RL_CVON), [GDC_AR_Lib](https://github.com/GdC-Framework/GDC_AR_Lib), [GDC_MM_Tools](https://github.com/GdC-Framework/GDC_MM_Tools).
- With tanin69, private: GDC Missions (renamed "GDC Missions tanin"), with the server configs of its missions and `MissionTests`, and the old mission addons.
- Here: the shared tools, the general list of the server's mods and the unpublished addons (GDC Terrains, GDC Loadouts, GDC Compositions). An addon gets its own repository the day it is published.

The tools here look for the other repositories **cloned in the same parent folder**. Add a new repository to `Workbench_GDC.bat`, `mod_supervision.py` and `publish_mod.py`. Last commits before each step: tags `avant-decoupage`, `avant-decoupage-2` and `avant-decoupage-3`. At the mods' old location, a redirect remains for each documentation page: the published version of MM Tools and the wiki point to them.

- Publish MM Tools with the new address of the help pages, then fix the links in the wiki.
- `run_mission_test.ps1 -Compile`, which the supervision needs, is in the private missions repository: decide whether it must come back here so that other admins can run the supervision.

## Mod names without "AR"

The addons' TITLE no longer contains "AR" (GDC Core, GDC Equipment, GDC Terrains, GDC Loadouts, GDC Mission Maker Tools); only GDC AR Lib keeps it, to tell it apart from Arma 3's GDC_Lib. IDs and folders are unchanged. At each mod's next publication:

- Check the name field in the Workbench publication dialog (*Publish Project*) and type the new name if it still shows the old one: Core 2.3.1 and Equipment 1.1.4 are still shown as "GDC AR Core" and "GDC AR Equipment" on the Workshop (the field seems to be filled with the name already registered).
- Tell the players that the old name becomes the new one, and update the wiki.

Changing a mod's ID as well (for example "GDC AR Equipment" → "GDC Equipment") is possible: the GUID, the Workshop, the dependencies, the servers' mod lists and the `{GUID}path` references do not move. To be done when the mod is published, along with:

- **Switch the launchers to GUIDs** in `-addons`: `run_mission_test.ps1` (missions repository), `Tools/MMLibrariesTests/run_tests.py` (GDC_MM_Tools).
- **`$<ID>:` prefix**: the loading screens plugin uses `$GDC AR Core:`, to be updated if GDC Core's ID changes.
- **Run *Update MM Libraries* again**: the index `Configs/MM Libraries/LibraryAddons.conf` stores each mod's ID.
- **Sync the Workbench again after publication** (`Tools/ModSync`): until then, the downloaded copy keeps the old ID with the same GUID as the local project.
- Refer to the project by its new ID in gdc-enfusion-mcp (or by the path of its `.gproj`).

## Coalition VON

- **Loudspeakers** (test of 2026-11-22: the loudspeaker of a radio placed on the ground did not seem to work). Likely cause: with no CVON settings in the server config or in the mission, CVON creates its settings with `new CVON_ServerSettings()`, without the default values of its `[Attribute]`s: loudspeakers, squelch, mute while transmitting and terrain effects are off. The `missionHeader.m_CVON_Settings` block is now in the server config template (`Configs/GDC MM/ServerTemplate.json` in MM Tools), so in every mission config.
  - Check that the server log shows "[CVON] Server settings from the server config's missionHeader" at startup.
  - Check in game: a player who does not have the frequency, less than 8 m from a radio placed on the ground and switched on, hears the call through the loudspeaker.
- **Murabat, starting frequency of vehicle radios** (CVON 3.2.4, [issue #42](https://github.com/CoalitionArma/Coalition-VON/issues/42)): in `Configs/Murabat_Frequencies.conf`, set `m_sVehicleFrequency` to 48000, remove the workaround (48000 at the head of `m_aSRFrequencies`) and put 31000 first again. Check in game that after the key fill, a vehicle's radio is on 48000.

## Modset maintenance

To be looked at as a whole (2026-12-11), together with the supervision below. Ideas noted along the way:

- **Download or update mods from the Workbench**, for mission makers (a GDC Mission Maker Tools plugin that reads the mission's `addons.json`, adds the dependencies and downloads what is missing). The API exists (`WorkshopApi.FindItem`, `WorkshopItem.AskDetail` then `Download(callback, revision)`, in the current profile), but nothing proves that it works in the Workbench outside a game: probe that first. A downloaded mod is only usable after a restart. Fallback: the dedicated server can download into a chosen folder (`-addonDownloadDir`). Today: join the GDC server in the game, then `Tools/ModSync`.
- **Dependency on Reforger Lobby**: RL is very active (10 versions between 2026-11-07 and 2026-12-09), but its changes sometimes break things for us (interface forced into Russian, fixed by GDC RL Fixes 1.0.2). Today: RL and PSCore versions pinned in the missions, fixes in GDC RL Fixes, reports on GitHub. A fork is not possible without the authors' agreement: RL is under APL-ND, PSCore under its own license, the repositories have no license (about 42,000 lines of scripts in total).

## Server configuration management

Idea discussed on 2026-12-26, nothing started. Goal: make handing a mission over from the mission maker (MM) to the admins safe and smooth (5 admins, 3 or 4 of them active on Arma Reforger), on a server managed with Pterodactyl.

**Principle: the MM only provides what is specific to the mission**, that is the `scenarioId` and the list of its mods. The rest comes from a single common file kept by the admins: common mods, server settings, ACE and CVON. Checked on the 23 configs of `_ServerConfigs/tanin69`: all the settings are identical; only the scenario and 0 to 4 mods change, placed before the 7 common mods, always in the same order.

- **Assembly**: common file + mission file + passwords, preferably when the server starts, otherwise in the upload script. Allow optional exceptions per mission (number of players, for example), pointed out to the admin. First test: reproduce the current configs exactly.
- **Automatic check**: scenario present in one of the listed mods, mods public on the Workshop, no duplicate and no `version`, no password, no `<…>` left in the assembled config. It does not replace the in-game test.
- **Submission by the MM**: GitHub issue form in a private GdC-Framework repository, separate from this one. MMs can read, admins can write; an admin approves with a label, then the mission file is saved and sent to the server. Each MM needs a GitHub account; otherwise an admin fills in the form, or a Discord bot uses the same check.
- **Choosing the mission in Pterodactyl**: `MISSION` variable as a drop-down list, through a `required|in:A,B,C` rule (seen in the code of panel 1.11.11; absent in 1.4.0). Only list the missions playable at the moment. The API cannot edit the egg: the line is pasted by hand in the panel. If the mission file is missing, refuse to start.
- **Passwords**: in the panel's variables, hidden from limited accounts, never in a repository or in the console.
- **Change mission with a restart**, not in game: ACE and CVON only read their settings at the first load, and each mission has its own mods. Server Admin Tools 1.7.1 does not manage missions; Scenario Reload Menu adds this feature, but its page says it has been broken in multiplayer since 1.6.
- **To gather before starting**: export of the current egg (without passwords), panel version, room for a test server, number of MMs and their GitHub accounts.
- **Proposed order**: common file, assembly and check (`Tools/ServerConfig`); then repository and form; then egg and upload to the server.

## Mod supervision on the GDC server

Done: the supervision runs on the PC, with Claude Code's `gdc-mod-supervision` skill and `Tools/ModSync` (old versions kept, comparison, conflicts, list order, compile test, page for the admins). It can already have the Windows dedicated server download a specific version of a mod (`version` field of the config, `-addonDownloadDir`).

What remains is the goal of this section: the supervision must no longer depend on the PC of the admin who has Claude Code. The GDC server (Linux, our game server) would do the mechanical work, and the final analysis would be done with Claude Code or, without a subscription, by uploading the results to claude.ai.

- Done (2026-12-06): the prerequisite, publishing enfusion-mcp-py for the other GDC admins. It became gdc-enfusion-mcp, public on GitHub (GdC-Framework/gdc-enfusion-mcp); the supervision uses its `.pak` reader.
- Run the supervision with a separate instance of the dedicated server (its own profile, port and mods folder), without touching the game server or its mods.
- Follow the updates of the modset's mods and keep the old version before each update, as `before` does on the PC.
- Port to Linux what needs it: `mod_supervision.py` (`My Games` paths), the gdc-enfusion-mcp tools it uses (`addon_snapshot`, `addon_diff`, `addon_exposure`, `mod_conflicts`: paths of the Windows profiles), and the compile test (`run_mission_test.ps1 -Compile`, today in PowerShell with the Windows executable).
- Only publish compact results: `report.json`, `conflicts.json`, comparisons of the files that affect GDC. The mods themselves do not leave the server.
- Write a claude.ai "supervision analysis" skill that takes these files as input, for an admin without Claude Code.
- To check before copying mod files anywhere other than the server: the Workshop's terms and the mods' licenses.

## Reports to mod authors

- Tell Bacon that the ZU-23 addon does not declare `BaconZU23_Turret_Deployed` and `Ural4320_ZU23` in any faction catalog, only in an old Game Master registry.
- Tell CVON's author that, with no settings in the server config or in the mission, a server loses loudspeakers, squelch, mute while transmitting and terrain effects (see "Coalition VON").
- **Feature requests to BI** (the first two come from *Purée de poix*, which needed scripts for what the game should provide):
  - **Detect an AI shot on the server** (the equivalent of Arma 3's "Fired" event handler). `OnProjectileShot` only covers players; `SCR_MuzzleEffectComponent.OnFired` only fires on the machines that display the shot (not on a dedicated server); OpsTrack has the clients relay the shots. Ask for a server event for every shot (player or AI, on foot or in a turret). Meanwhile, `GDC_FirstShotFlagEntity` (GDC Missions) watches the ammunition every 0.5 s.
  - **Count the living players of a faction, on an event** (death of a player), for conditions such as "half of the group is down". Neither the game, nor the Scenario Framework, nor TILW offers it. Meanwhile, `GDC_PlayersLostFlagEntity` (GDC Missions) counts every 5 s.
  - **Shade the relief on the 2D map of every terrain** (the equivalent of `drawShaded` in Arma 3's `RscMapControl`, which our mod STDR_map_shadow set to 0.4). In Reforger, shading only exists if it is drawn in the terrain's background image (`Satellite background image` of the `MapEntity`): a mod therefore has to replace the image of each terrain, which raises the question of licenses for modded terrains. Ask for shading computed by the engine from the elevations, with an intensity set in the map config (`MapPropsDefault.conf`).
