# Migration vers le Reforger Lobby d'origine

Note de référence : pourquoi GDC quitte Reforger Lobby Community (RLC, 0315131312150202) pour le Reforger Lobby d'origine (RL, 5EAF2B0473DB5A99), ce qui a été décidé et vérifié. Ce qui reste à faire est dans le [BACKLOG](../../BACKLOG.md), rubrique « Migration vers le Reforger Lobby d'origine ».

`migrate_missions.py` a écrit les réglages GDC du mode de jeu dans les 24 missions du dépôt et leur liste de mods (05/12/2026).

Publiés le 09/12/2026 : GDC RL Fixes 1.0.0, GDC Core 2.8.0, GDC AR Lib 1.7.1 et GDC Mission Maker Tools 1.1.0.

## Pourquoi

Community (Wayward_S0n) est figé depuis sa 1.8.23 du 29/08/2026, sans code publié : ses failles ne seront jamais corrigées. RL (Seskel) est actif, publie son code avec un peu de retard sur la branche `RamboKZ` de [JiraF4/PlayableSelector](https://github.com/JiraF4/PlayableSelector), et a corrigé ces failles, documentées dans son `PS_PlayableControllerComponent.c` (journal `[PS_AntiCheat]` des tentatives en plus). Les deux dépendent de PSCore.

Failles de Community (requêtes au serveur sans contrôle suffisant, vérifiées dans son code le 05/12/2026). Il faut un client capable d'envoyer ces requêtes (outil de triche) : ce ne sont pas des boutons de l'interface.

| N° RL | Requête dans Community | Contrôle dans Community | Qui peut l'exploiter | Effet | Correction dans RL |
|---|---|---|---|---|---|
| BUG-110 | `RPC_GetArmaIdFromServer_Server` | aucun | tout joueur | obtenir l'identité du compte Bohemia de n'importe quel joueur (celle des listes d'admins et de bannissements) | soi-même ou admin |
| BUG-129 | `RPC_KickPlayer` | rôle ≠ `NONE` | Game Master non admin | expulser n'importe quel joueur du serveur | admin seulement |
| BUG-129 | `RPC_FactionLockSwitch` | rôle ≠ `NONE` | Game Master non admin | verrouiller ou déverrouiller les factions | admin seulement |
| BUG-129 | `RPC_SetPlayerState` | rôle ≠ `NONE` pour un autre joueur | Game Master non admin | changer l'état « prêt » d'un autre joueur | admin pour un autre joueur |
| BUG-120, BUG-129 | `RPC_ChangeFactionKey` | rôle ≠ `NONE` pour un autre joueur ; faction non validée | Game Master non admin ; tout joueur pour la faction | changer un autre joueur de faction ; fausser l'équilibrage avec une faction arbitraire | admin pour un autre joueur ; faction vérifiée |
| BUG-108 | `RPC_ForceSwitch` | aucun | tout joueur | agir sur n'importe quel joueur cible | soi-même ou admin |
| BUG-109, BUG-129 | `RPC_SetPlayerPlayable` | appelant non comparé à la cible | tout joueur | sortir de son slot un autre joueur non épinglé | soi-même ou admin, plus contrôles de nullité |

Coalition Lobby a été écarté pour l'instant (01/12/2026) : il impose un autre modèle de mission (groupes et rôles décrits par configuration, personnage créé à la prise du slot). Pistes d'étude dans le BACKLOG.

## Décisions

- Le lobby est un choix de mission (les missions COE2 ne le chargent pas) : ni GDC Core ni GDC AR Lib ne l'apportent. Il est listé dans la config serveur de chaque mission RL avec **PSCore et GDC RL Fixes, sans version fixée**. Ordre : GDC Core → PSCore → RL → GDC RL Fixes → GDC AR Lib → GDC Equipment. La règle est dans `Configs/GDC MM/ServerMods.conf` (MM Tools), lue par le plugin Server Config et par `Tools/ModSync/mod_supervision.py`.
- Plus aucune version fixée dans les listes de serveur (tanin69, 26/12/2026) : une mission est retestée avant chaque séance, première fois ou reprise, donc avec les versions que le serveur chargera. Une version ne se fixe que pour dépanner, si une mise à jour casse une mission, et se retire ensuite.
- Pas de contournement de RL dans GDC RL Fixes (tanin69, 04/12/2026). On suit le fonctionnement de RL : un véhicule d'IA qui roule dès le début de la partie apparaît au passage en partie (code lobby de TILW, compilé grâce à GDC RL Fixes) ; un véhicule qui doit rouler pendant le gel prend `m_bEnableMoveOnFreeze` ; caisses, objets et infanterie peuvent apparaître avant la partie.
- Valeurs GDC écrites dans chaque mission plutôt que de remplacer le prefab de RL (tanin69, 05/12/2026). Le squelette de mission de MM Tools les écrit, la règle 4.3 de Check Mission les contrôle.

| Réglage | Community | RL par défaut | Valeur GDC |
|---|---|---|---|
| Gel dur au départ (`m_iHardFreezeTime`) | aucun | 10 s | 0 |
| Passage automatique du briefing au jeu (`m_bStageTimerEnabled`) | jamais | après 10 min | 0 : c'est le CdO qui lance la partie |
| Places non prises (`m_bRemoveRedundantUnits`) | laissées | supprimées | 0 : laissées |
| Menu de groupe vanilla (`m_bDisableVanillaGroupMenu`) | disponible | désactivé | 0 : conservé (couleurs CSI des chefs) |
| `m_bDisableChat` | — | 0 | 0 : sous RL, 1 coupe aussi les notifications, dont les résultats d'examen ACE |

## Faits vérifiés

- **Compatibilité des addons.**
  - GDC RL Fixes dépend de RL. Le charger avec Community charge deux lobbies : le jeu ne démarre pas (`Multiple declaration of class 'PS_…'`, `Can't compile "Game" script module!`, essai du 05/12/2026). Règle : GDC RL Fixes seulement avec RL, le pont GDC RL-CVON seulement avec Community.
  - Les addons de Mine et de Skip déclarent Community en dépendance : leurs missions restent sous Community tant qu'ils ne republient pas sans elle.
- **Versions des dépendances sur le serveur.**
  - Une dépendance listée avec une version l'emporte sur celle que déclare le mod qui en dépend. Essai : PSCore 1.6.12 listé, RL 1.6.121 qui déclare 1.6.13 ; le serveur charge 1.6.12.
  - Une dépendance non listée prend sa dernière version.
- **Différences de RL.**
  - RL ne définit pas `PS_LOBBY` (Community le définit). Le code lobby de TILW (tickets, réapparition, places non prises, marqueurs) ne compile qu'avec GDC RL Fixes.
  - GDC AR Lib ne corrige rien de TILW (décision du 09/12/2026 : ce n'est pas son rôle). Avec GDC RL Fixes listé avant la Lib, TILW fait seul tout ce qui attend le début de la partie : équipages, générateurs, relance des conditions, heure de départ. Si TILW est compilé avant GDC RL Fixes, son code lobby manque, et GDC RL Fixes l'écrit en erreur dans le log du serveur.
  - RL refuse le démarrage d'un moteur tant que le gel n'est pas fini, lobby et briefing compris (`OnBeforeEngineStart`), sauf `m_bEnableMoveOnFreeze`. Un véhicule d'IA apparu avant la partie ne peut pas partir et son équipage descend (Davay : 18 s).
- **Défauts communs aux deux lobbies.**
  - `PS_GameModeCoop.OnPlayerConnected` n'appelle pas `super`, dans les deux lobbies. GDC Core 2.7.0 inscrit les joueurs dans CVON par `GetOnPlayerConnected()`.
  - `TILW_SetFactionTicketCount` perd le compteur d'une faction absente de *Faction Respawn Count* : *Edit Respawn Tickets* ne fait rien. Il faut déclarer chaque faction concernée (règle 4.12 de Check Mission). Pas signalé à Til (défaut mineur).
- **Tests sous RL 1.6.121** (`Tools/MissionTests`, `-Lobby RL`) : `Voice` 13/13, `Support` 78/78, `Teleport`, `Tilw` 21/21 (avec GDC RL Fixes, sans correctif de TILW dans la Lib, 09/12/2026), Check Mission Tests 330/330 (09/12/2026).
- **Mine sous Community** : *El Golpe Reforged* (ProjectMine3), avec sa config serveur (GDC Core, GDC RL-CVON, GDC AR Lib, ProjectMine3, OpsTrack, sans version), compile et démarre sur le serveur dédié local avec GDC Core 2.8.0 et GDC AR Lib 1.7.0, avec les mêmes erreurs qu'avec Core 2.6.0 et Lib 1.5.1 (05/12/2026, sans joueur). Refait le 09/12/2026 avec ProjectMine3 1.5.10 (publié ce jour, quatre layers d'*El Golpe* changés, toujours dépendant de Community), GDC Core 2.8.0 et GDC AR Lib 1.7.1 (sans correctif de TILW), deux clients : compilation, démarrage et connexions OK, `PS_LOBBY` défini (le pont GDC RL-CVON amène le lobby avant la Lib, donc avant TILW), aucune erreur de GDC ni de TILW. Les erreurs sont les mêmes que le 04/12 : 64 « Index out of bounds » de l'IA du jeu (`SCR_AIConfigComponent.PerformGoalReaction`, groupe d'IA de la mission ou d'un de ses mods, non cherché), ressources de Mogadishu et du jeu.

## Voix sous RL

Sous RL, un joueur sans personnage vivant (lobby, briefing) parle par un proxy, avec la voix du jeu (`PS_MenuVoN`, `PS_VoNRoomsManager`) ; CVON ne transmet que pour un personnage vivant. Un mort garde son cadavre et CVON l'écoute depuis sa caméra ; GDC Core 2.8.0 surcharge le hook `CanHearWhileDead` de CVON 3.2.6 pour qu'il entende les vivants en voix directe.

| État | Voix |
|---|---|
| Lobby, briefing | Voix du jeu (proxy de RL, ses salons) et TeamSpeak dans le salon habituel du joueur : CVON n'a pas encore pris la main sur TeamSpeak |
| Partie, vivant | CVON (TeamSpeak), qui déplace le joueur dans son salon à l'apparition du personnage ; RL coupe le proxy des vivants, CVON bloque la voix du jeu |
| Mort | Parle aux autres morts par la voix du jeu (salons spectateurs de RL), inaudible des vivants ; entend les vivants autour de sa caméra, en voix directe, dès qu'elle a quitté le corps (GDC Core 2.8.0) |

Décisions :

- Le pont GDC RL-CVON n'est plus chargé sous RL. Il reste publié, inchangé, pour les missions sous Community et pour la config de retour arrière (Community + pont + GDC Core 2.7.0).
- Choix A pour les premiers tests : laisser la voix du jeu de RL. Une double voix n'arrive que si quelqu'un appuie sur la touche de voix du jeu (consigne : ne pas l'utiliser). Repli B si elle gêne : empêcher RL d'activer sa voix de menu quand CVON est présent (`PS_MenuVoN.Activate`, dans un addon qui dépend de RL), à condition que les morts puissent encore se parler.
- TvT : avant le choix des slots, chaque camp rejoint son propre salon TeamSpeak ; au début de la partie, CVON déplace tout le monde et sépare les camps.
- La voix du jeu doit rester activée et audible dans les options du jeu.
