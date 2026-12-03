# Excluded addon loaded (GDC)

English | [Français](gdc-excluded-addons.fr.md)

Rule 2.4 · error · GDC convention

## What happens
Some addons break GDC missions. If one is loaded in the Workbench, the mission may depend on it, and then the server and the players load it too.

## Excluded addons
None for now.

The list is in the rule catalogue (`GDC_MMCheckCatalog.GetExcludedAddons`): keep both in step.

## What to do
Remove the addon from the dependencies of the mission addon, and from the server's mod list.

## When to remove an addon from the list
When the conflict is fixed, by the addon or by Reforger Lobby: check it in game before removing it.

## History
- 2026-11-18: Anarchy Map Markers & Drawings already excluded from the server configs of Reforger Lobby missions.
- 2026-11-21: rule written.
- 2026-12-03: Anarchy Map Markers & Drawings removed from the list: GDC no longer uses it at all, until further notice.
