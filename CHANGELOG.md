# Changelog

Versions publiées sur le Workshop Bohemia, par mod, de la plus récente à la plus ancienne. Le texte de chaque version reprend celui publié sur le Workshop, en anglais : `ADDED`, `FIXED`, `CHANGED`. Les dates sont en UTC.

À compléter à chaque publication. Sont suivis ici GDC Core, GDC Equipment, GDC RL-CVON et GDC RL Fixes ; un autre mod s'ajoute à sa prochaine publication. Dans leur propre dépôt : [GDC AR Lib](https://github.com/GdC-Framework/GDC_AR_Lib/blob/main/CHANGELOG.md) et [GDC Mission Maker Tools](https://github.com/GdC-Framework/GDC_MM_Tools/blob/main/CHANGELOG.md).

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
