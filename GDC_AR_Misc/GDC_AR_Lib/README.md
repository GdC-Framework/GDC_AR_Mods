# GDC AR Lib

English | [Français](README.fr.md)

A library of features for the missions of the Grèce de canards community, intended for mission makers.

To use it, add GDC AR Lib as a dependency of your addon, or tick it in "Open With Addons" when starting Workbench.

It depends on TILW and Coalition VON. It does not depend on any lobby: it works with Reforger Lobby as with any other.

## New features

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

### Areas shown on the map

Prefab: `Prefabs/Markers/GDC_Marker_Area.et`, a polyline that can be shown on the in-game map with an outline and, if it is closed, a fill. Colours, width and opacity are adjustable. It is also used to define the target areas of the mortar support.

### Icons shown on the map

Prefabs `Prefabs/Markers/GDC_Marker_Icon_*.et`, one per icon image set: `Tactical` (tactical map icons), `Drawn` (the same, hand-drawn style), `Tasks` (tasks), `Topographic` (map places and landmarks), `UnitsOpfor`, `UnitsBlufor` and `UnitsIndfor` (unit types). The icon name is copied from the image set (open the `.imageset` file set in the prefab). Settings: colour, fixed size on the screen or size in meters (the icon then follows the zoom, with a minimum size), rotation with the entity for arrows, label under the icon, description on hover and factions that see the marker (all if the list is empty).

### Per-slot radios

Short-range and long-range radio frequencies, set per slot on playable groups (`SCR_AIGroup`), with Coalition VON. A slot can have several radios. A common long-range frequency can apply to group members with no frequency of their own.

## Other features

- **AI artillery:** `Prefabs/AI/Artillery/GDC_ArtilleryFireSupport.et`, mortar fire served by AI, triggered by a TILW mission flag.
- **TILW with any lobby:** TILW only reaches the lobby when it is compiled after Reforger Lobby Community, and never under the original Reforger Lobby. The library gives it the base game mode instead, so vehicle crews, spawners at the game start, the game start recheck and the start time reset work with any lobby. Lobby tickets stay unavailable.
- **`GDC_FollowNearestPlayerEntity`:** places an entity on the player closest to a reference, at an adjustable interval.
- **`GDC_ForceGroupActiveLODComponent`:** keeps an AI group in full simulation, regardless of its distance from players.
- **GDC Import Loading Screens:** Resource Manager plugin that imports the loading screens prepared in `_Media` into GDC Core.

## License

Arma Public License Share Alike (APL-SA), © 2025-2026 tanin69 / Grèce de canards. Details and exceptions: [LICENSING.md](../../LICENSING.md).
