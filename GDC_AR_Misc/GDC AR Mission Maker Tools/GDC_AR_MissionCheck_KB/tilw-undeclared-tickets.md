# TILW tickets of an undeclared faction

English | [Français](tilw-undeclared-tickets.fr.md)

Rule 4.12 · error · addon behaviour

## What happens
An *Edit Respawn Tickets* instruction aimed at a faction missing from the *Faction Respawn Count* of the game mode does nothing: the faction gets no ticket and its dead players do not respawn. No error in the log.

## Cause
`TILW_SetFactionTicketCount` (TILW 1.0.128, `TILW_PS_GameModeCoop_M.c`) stores the count of a new faction only in `m_mFactionRespawnCount`, a map that does not hold its values (`map<FactionKey, PS_FactionRespawnCount>` without `ref`): the count is destroyed at once. A faction already declared in the game mode keeps its count. Same with both lobbies.

## Evidence
`Tilw` scenario of `Tools/MissionTests`, 2026-12-05: the tickets given to an undeclared faction were lost and the dead player stayed a spectator; once the faction was declared with 0 tickets, the tickets read back 3 and the dead player respawned.

## What to do
In the game mode, add the faction to *Faction Respawn Count* (`m_aFactionRespawnCount`), with 0 tickets.

## When to remove the rule
When TILW holds the counts it creates (`ref`): check TILW at each update.

## History
- 2026-12-05: bug found, rule written (TILW 1.0.128). Not reported to TILW's author: minor and easy to work around.
