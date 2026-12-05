# Moving TILW vehicle spawned before the game

English | [Français](rl-pregame-vehicle-crew.fr.md)

Rule 4.11 · warning · addon behaviour

## What happens
A vehicle spawned by a TILW spawner before the game (`m_pregameSpawn` ticked), with a crew that has waypoints, never leaves: about 20 s after the spawn, still before the game, its crew gets out and never gets back in. A gunner leaves his turret too.

## Cause
Reforger Lobby refuses to start an engine until the freeze time is over, lobby and briefing included (`OnBeforeEngineStart`, `PS_M_VehicleControllerComponent.c`). The AI driver tries to drive to its waypoint, fails, and the crew dismounts.

## Evidence
Davay test of 2026-12-05 under Reforger Lobby 1.6.121: the two M1025 patrols spawned before the game had their crews out at +19 to +21 s, turrets empty at the end. Spawned at the game start, their crews got in and they drove their patrols. A crew without waypoints (Ural ZU-23) stays in place.

## What to do
Untick `m_pregameSpawn`: the vehicle and its crew spawn at the game start. Far from the players, the crew gets in only once they come closer (AI at max LOD): about 50 s after the start on Davay.

A vehicle that must drive during the freeze time needs `m_bEnableMoveOnFreeze` on its vehicle controller instead.

## When to remove the rule
When Reforger Lobby lets AI drivers start their engine before the game.

## History
- 2026-12-05: cause found on Davay, rule written (Reforger Lobby 1.6.121).
