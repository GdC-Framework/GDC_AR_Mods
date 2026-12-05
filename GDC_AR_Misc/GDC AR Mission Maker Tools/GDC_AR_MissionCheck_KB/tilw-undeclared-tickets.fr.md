# Tickets TILW d'une faction non déclarée

[English](tilw-undeclared-tickets.md) | Français

Règle 4.12 · erreur · comportement d'addon

## Ce qui se passe
Une instruction *Edit Respawn Tickets* visant une faction absente du *Faction Respawn Count* du mode de jeu ne fait rien : la faction ne reçoit aucun ticket et ses joueurs morts ne réapparaissent pas. Aucune erreur dans le log.

## Cause
`TILW_SetFactionTicketCount` (TILW 1.0.128, `TILW_PS_GameModeCoop_M.c`) range le compteur d'une nouvelle faction dans `m_mFactionRespawnCount` seulement, une table qui ne tient pas ses valeurs (`map<FactionKey, PS_FactionRespawnCount>` sans `ref`) : le compteur est détruit aussitôt. Une faction déjà déclarée dans le mode de jeu garde son compteur. Pareil sous les deux lobbies.

## Preuve
Scénario `Tilw` de `Tools/MissionTests`, 05/12/2026 : les tickets donnés à une faction non déclarée étaient perdus et le joueur mort restait spectateur ; une fois la faction déclarée avec 0 ticket, les tickets relus valaient 3 et le joueur mort est réapparu.

## Que faire
Dans le mode de jeu, ajoutez la faction au *Faction Respawn Count* (`m_aFactionRespawnCount`), avec 0 ticket.

## Quand retirer la règle
Quand TILW tiendra les compteurs qu'il crée (`ref`) : regarder TILW à chaque mise à jour.

## Historique
- 05/12/2026 : défaut trouvé, règle écrite (TILW 1.0.128). Non signalé à l'auteur de TILW : mineur et facile à contourner.
