# Discouraged addon loaded (GDC)

English | [Français](gdc-excluded-addons.fr.md)

Rule 2.4 · warning · GDC convention

## What happens
Some addons cause or may cause problems in GDC missions. If one is loaded in the Workbench, the mission may depend on it, and then the server and the players load it too.

## Discouraged addons
| Addon | Reported | Why |
|---|---|---|
| Anarchy Map Markers & Drawings (69A510CE600D1126) | in Reforger Lobby missions | possible incompatibility with Reforger Lobby: both change the map markers (`SCR_MapMarkersUI`) and its radial menu; not checked in game yet |

The list is in the rule catalogue (`GDC_MMCheckCatalog.GetExcludedAddons`): keep both in step.

## What to do
Remove the addon from the dependencies of the mission addon, and from the server's mod list.

## When to remove an addon from the list
When the game shows there is no conflict, or that it is fixed by the addon or by Reforger Lobby.

## History
- 2026-11-18: Anarchy Map Markers & Drawings already excluded from the server configs of Reforger Lobby missions.
- 2026-11-21: rule written.
- 2026-12-03: Anarchy Map Markers & Drawings removed from the list: GDC no longer uses it at all, until further notice.
- 2026-12-09: Anarchy Map Markers & Drawings back, as a warning (a mission maker may add it by hand); the rule becomes a warning.
