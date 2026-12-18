# GDC AR Lib

English | [Français](README.fr.md)

A library of features for the missions of the Grèce de canards community, intended for mission makers.

To use it, add GDC AR Lib as a dependency of your addon, or tick it in "Open With Addons" when starting Workbench.

It depends on TILW and Coalition VON. It does not depend on any lobby: it works with Reforger Lobby as with any other.

The mission maker guides are on the [GDC wiki](https://wiki.grecedecanards.fr/arma:createurs_de_missions:arma_reforger:start), in French.

## Contents

- [Players](#players): teleport with time skip, virtual mortar fire support
- [Map](#map): area markers shown on the map, markers shown on the map
- [Radios](#radios): per-slot radios
- [AI](#ai): "static" AI that hold their position, random patrol in a zone, artillery served by AI, AI group always active
- [Mission logic](#mission-logic): trigger on a TILW flag, entity following the nearest player

## Players

### Teleport with time skip

Prefab: `Prefabs/Teleport/GDC_Teleport.et`. Place it as a root entity next to the object used as the starting point (a flag, for example), never as a child of that object.

- **Destination:** the name of an entity in the world. Players arrive spread out around it.
- **`INDIVIDUAL` mode:** each player uses the action and travels alone.
- **`GROUP` mode:** only the group leader sees the action. The leader takes along the group's players within an adjustable radius around the module.
- **`ALL_PLAYERS` mode:** only a player of the set minimum rank sees the action. That player takes along all the players within the radius, whatever their group.
- **In `GROUP` and `ALL_PLAYERS` modes:** AI, dead players and players in a vehicle stay behind.
- **Line on the ground:** optional, in `GROUP` and `ALL_PLAYERS` modes. A white line drawn on the ground in game shows the radius, so that players see where to gather. Its width (0.15 m by default) and its material can be set. It follows the terrain only: roads, building floors and tall grass hide it. In the World Editor, the same circle is shown while the module is selected.
- **Time skip:** durations of the fade, the black screen and the return of the picture. If all three are 0, the teleport is immediate.
- **Text:** optional, shown on a light veil, for example "Two hours later...".
- **Image:** optional, centred on the black screen, limited to a share of the screen (60% by default) and never enlarged beyond its native resolution.
- **Sound:** game sounds follow the fade, and this can be turned off. Voice and radio are not cut.
- **Time:** optional, the game clock takes the set value (hour and minutes) once the travellers' screens are black. It changes for all players in the world, even those who stay behind, and only at the first use of the module. The weather doesn't change.

### Virtual mortar fire support

Prefab: `Prefabs/Support/GDC_FireSupport_Mortar.et`. Shells are simulated, with no mortar or crew. The module position stands for the position of the tubes, for flight time and range.

Players request fire from a panel opened through the map's radial menu. They choose the ammunition, the number of rounds and the dispersion, within the limits set on the module.

- **Target designation:** `ARCADE` by clicking on the map, with a marker and the impact area shown, or `MILSIM` by coordinates typed by hand, with nothing shown on the map.
- **Access:** minimum rank and/or an item to carry. If both are set, both are required. Without them, the player doesn't see the support.
- **Limits:** number of missions, delay between two missions, allowed or forbidden target areas.
- **Range:** the range rings of each ammunition are visible in the World Editor. A mortar symbol can also be shown on the in-game map.

## Map

### Area markers shown on the map

Prefab: `Prefabs/Markers/GDC_Marker_Area.et`, a polyline that can be shown on the in-game map with an outline and, if it is closed, a fill. Colours, width and opacity are adjustable. It is also used to define the target areas of the mortar support and the zone of a random patrol.

### Markers shown on the map

Prefabs `Prefabs/Markers/GDC_Marker_Icon_*.et`, one per icon image set: `Tactical` (tactical map icons), `Drawn` (the same, hand-drawn style), `Tasks` (tasks), `Topographic` (map places and landmarks), `UnitsOpfor`, `UnitsBlufor` and `UnitsIndfor` (unit types). The icon name is copied from the image set (open the `.imageset` file set in the prefab).

Settings:

  - colour (of the icon and of its label),
  - fixed size on the screen or size in meters (the icon then follows the zoom, with a minimum size),
  - rotation with the entity for arrows,
  - label under the icon (its size follows the icon size, and so the zoom when the size is in meters: it is set relative to the icon width, 0.4 by default, with a smallest size on the screen),
  - description on hover,
  - factions that see the marker (all if the list is empty).

## Radios

### Per-slot radios

Short-range and long-range radio frequencies, set per slot on playable groups (`SCR_AIGroup`), with Coalition VON. A slot can have several radios. A common long-range frequency can apply to group members with no frequency of their own.

## AI

### "Static" AI that hold their position

Prefab: `Prefabs/AI/Waypoints/GDC_AIWaypoint_HoldPosition.et`, a Defend waypoint whose soldiers stay inside its radius (Completion Radius, 2 m by default) even under fire: they shoot, change stance and heal themselves, but do not look for cover elsewhere, back off or go and investigate.

For a trench or a post placed by the mission: place one post (`PatrolPoint_ObservationPoint` or `LoiterPoint_LeanLeft/Right`) per soldier, inside the radius. The soldiers are teleported to them at start (FastInit). Option: flee grenades, then come back. The `GDC_AIHoldPositionSetting` setting can also be added to the Settings of another waypoint.

### Random patrol in a zone

Prefab: `Prefabs/AI/Waypoints/GDC_AIWaypoint_RandomPatrol.et`, a waypoint for AI groups. The group walks to a random point inside a polyline of the world, stops there, then picks another point, endlessly.

- **Zone Polyline Name:** the name of a polyline of the world, with at least 3 points and sides that do not cross. Its last point joins the first. To draw it: Vector tool (V key) in the World Editor, then New Polyline. The polyline is visible in the World Editor only, not in game.
- **Min Distance:** shortest distance to the next point (100 m by default), so that the patrol crosses its zone. In a zone too small for it, the farthest point found is used.
- **Max Slope:** steepest ground the group is sent to (30° by default). Points in water are skipped too.
- **Min Wait / Max Wait:** length of the stop at each point, drawn between the two (0 to 20 s by default). Both at 0: no stop.
- **Move Waypoint Prefab:** waypoint used for each move. Patrol (the default) makes the group walk, Move makes it run.
- **Never completed:** like a Cycle waypoint, the waypoints after it in the group's list are never reached.
- **Several groups** can share one waypoint, each with its own points, including groups spawned during the mission that receive it by its name.
- **Unreachable point:** it is given up after a while (2 minutes at least, longer for a far point), and another one is drawn.
- **Without a valid polyline,** the waypoint behaves as a plain Patrol waypoint, and an error is written in the log.

### Artillery served by AI

Prefab: `Prefabs/AI/Artillery/GDC_ArtilleryFireSupport.et`, mortar fire served by AI, triggered by a TILW mission flag.

### AI group always active

`GDC_ForceGroupActiveLODComponent` keeps an AI group in full simulation, regardless of its distance from players.

## Mission logic

### Trigger on a TILW flag

`GDC_CustomTriggerConditionsTilwFlag`, custom condition for a Scenario Framework trigger: the trigger fires when a TILW mission flag is set, or cleared.

### Entity following the nearest player

`GDC_FollowNearestPlayerEntity` places an entity on the player closest to a reference, at an adjustable interval.

## License

Arma Public License Share Alike (APL-SA), © 2025-2026 tanin69 / Grèce de canards. Details and exceptions: [LICENSING.md](../../LICENSING.md).
