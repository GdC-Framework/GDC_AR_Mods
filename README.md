# GDC AR Mods

Shared tools and unpublished addons of the Grèce de canards community for Arma Reforger.

[Changelog](CHANGELOG.md) · [Backlog](BACKLOG.md) · [Guides for mission makers on the GDC wiki](https://wiki.grecedecanards.fr/arma:createurs_de_missions:arma_reforger:start) (in French)

## Mods with their own repository

To use the tools of this repository, clone them next to it, in the same parent folder.

- [GDC_Core](https://github.com/GdC-Framework/GDC_Core): base addon of the GDC modset
- [GDC_Equipment](https://github.com/GdC-Framework/GDC_Equipment): weapons, vehicles and equipment
- [GDC_RL_Fixes](https://github.com/GdC-Framework/GDC_RL_Fixes): workarounds for Reforger Lobby defects
- [GDC_RL_CVON](https://github.com/GdC-Framework/GDC_RL_CVON): bridge between Reforger Lobby Community and Coalition VON
- [GDC_AR_Lib](https://github.com/GdC-Framework/GDC_AR_Lib): library of features for missions
- [GDC_MM_Tools](https://github.com/GdC-Framework/GDC_MM_Tools): GDC Mission Maker Tools, Workbench tools for mission makers

The missions left this repository in December 2026.

## Unpublished addons

- **GDC Loadouts** (`GDC_AR_Misc/GDC_AR_Loadouts`): player roles per faction (currently RHS USMC), added to the vanilla `LoadoutManager_Editor.et` used by COE2 and Game Master worlds
- **GDC Compositions** (`GDC_AR_Misc/GDC_AR_Compositions`): a few compositions with their Rpl component enabled, so that a server can spawn them during the game. `tools/convert_compo_to_json.py` converts one to the format of [Darc Missions](https://github.com/mokdevel/DarcMods/tree/main/DarcMissions/docs).
- **GDC Terrains** (`GDC_AR_ModPack/GDC_AR_Terrains`): terrain modpack

## Tools

Details and options are at the head of each script. `mod_supervision.py` and `publish_mod.py` run with the Python of [gdc-enfusion-mcp](https://github.com/GdC-Framework/gdc-enfusion-mcp).

| Tool | Use |
|---|---|
| `Tools/ModSync/sync_workbench_mods.bat` | Copies the game's up-to-date mods to the Workbench. Close both first. |
| `Tools/ModSync/mod_supervision.py` | Supervision of the mods GDC depends on: what changed, conflicts, load order. Claude Code runs it with the `gdc-mod-supervision` skill. |
| `Tools/Publish/publish_mod.py` | Publishes an update of a mod to the Workshop from the command line |
| `Tools/ServerLogReport/server_log_report.bat` | Drop a server `console.log` on it: HTML report with FPS, players, AI, deaths and loaded mods |
| `Tools/Workbench/Workbench_GDC.bat` | Opens the Workbench on GDC Missions with the GDC addons |

### Order of a server mod list

1. The terrain
2. The mission's own mods, without the dependencies they bring
3. GDC Core
4. PSCore, Reforger Lobby and GDC RL Fixes (Reforger Lobby missions only)
5. GDC AR Lib, then GDC Equipment
6. The mission addon

ACE must load before Coalition VON, PSCore and Reforger Lobby. No version is pinned: each mission is tested again before it is played. The rule is in `Configs/GDC MM/ServerMods.conf` (GDC_MM_Tools); `mod_supervision.py order` checks the lists. The general list is `GDC_AR_Missions/_ServerConfigs/addons.json`.

## Server settings

The template of the GDC server config is `Configs/GDC MM/ServerTemplate.json` in GDC_MM_Tools. The *Server Config* plugin copies it for each mission and fills in the scenario and the mods. `<RCON_PASSWORD>`, `<GAME_PASSWORD>` and `<ADMIN_PASSWORD>` stay as they are in the files: the real passwords are only on the server.

To change a setting: change it on the server, in the template and in the tables below, run *Server Config* again on the missions, then **restart the server**. ACE and CVON only read `missionHeader` at the first mission load. A misspelled field name is ignored without a message.

**ACE** (`missionHeader.m_ACE_Settings`), only what differs from the mod's defaults when this table was written (ACE 1.5.41):

| Block | Field | GDC | Default |
|---|---|---|---|
| `m_ACE_Finger_Settings` | `m_fPingRangeM` | 3 | 10 |
| | `m_fMapPointingRangeM` | 3 | 10 |
| `m_ACE_Medical_Core` | `m_fMedicalKitHealingPerExecution` | 8 | 10 |
| | `m_ePainScreenEffectType` | 4 (radial blur) | 1 (white flash) |
| | `m_fSecondChanceOnHead` | 1 | 0 |
| `m_ACE_Medical_Breathing` (complications off) | `m_fAirwayObstructionChance` | 0 | 0.15 |
| | `m_fVomitChancePerMinute` | 0 | 0.1 |
| | `m_fPneumothoraxChance` | 0 | 0.51 |
| | `m_fPneumothoraxDeteriorationChancePerMinute` | 0 | 0.5 |
| | `m_fPneumothoraxArrestEnabled` | false | true |
| | `m_fTensionPneumothoraxChance` | 0 | 0.15 |
| | `m_bPaCO2Enabled` | false | true |

**Coalition VON** (`missionHeader.m_CVON_Settings`). Write all ten fields: a missing one takes CVON's default, not the mission's value. The server log must show `[CVON] Server settings from the server config's missionHeader`.

| Field | GDC | Default |
|---|---|---|
| `m_eRadioGameAudio` (game sounds mixed with transmissions) | 1 (forced for all) | 0 (player's choice) |
| `m_bRadioVoicePickup` (the microphone picks up voices nearby) | true | false |
| `m_bTerrainInterference` | true | true |
| `m_fTerrainInterferenceStrength` | 0.5 | 0.5 |
| `m_eRadioDuplex` | 0 (half duplex) | 0 |
| `m_bSquelchTones` | true | true |
| `m_bTransmissionCutOff` (cut when the speaker falls) | true | true |
| `m_bHandheldSpeakers` | true | true |
| `m_bDroppedRadiosTransmit` | true | true |
| `m_fAIHearing` (enemy AI hear players talk) | 0.3 | 0 |

## _Media

Source images, kept outside the addons so that the Workbench does not show them, and stored with **Git LFS** (run `git lfs install` once).

- `Thumbnails/`: mission thumbnails; `Workshop/`: images of the Workshop pages; `Icons/`: archived icons; `Textures/`: sources of the custom textures; `Docs/`: sources of player documents, exported to the wiki
- `Shootings/` and `Wiki_media/`: screenshot sessions and wiki images, **not in git**
- No accents or special characters in file and folder names: the Workbench ignores such folders. Avoid heavy files: GitHub's free LFS quota is limited.

## License

[Arma Public License Share Alike (APL-SA)](LICENSE), © 2025-2026 tanin69 / Grèce de canards. When you reuse this work, credit **"tanin69 / Grèce de canards"**.

APL-SA in short (only the full text is binding): you may adapt and share this material if you credit the author, do not use it commercially, use it in Arma games only, and share what you build from it under the same license.

Exceptions:

- **CPC badge**, the GDC emblem, in `cpc_badge.*` (`_Media`): derived from the *Canard PC* magazine and used with its permission. Do not reuse it without Canard PC's permission.
- **Bohemia Interactive content**: some files modify or build on Arma Reforger files. Our changes are under APL-SA; the original content remains Bohemia Interactive's, under its own terms.
- **Other mods' content**: some files replace a file of another mod at the same path (RHS - Status Quo, COALITION Squad Interface, Chungus Launchers, REAPER AI Helicopters) and only work with that mod. They hold only our changes, which are under APL-SA; the mod's content remains its authors'.
- **Screenshots**: the loading screens and Workshop images are in-game screenshots taken by tanin69. They show Arma Reforger and mod content, which remains its authors'.
