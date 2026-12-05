# Backlog

Travaux à faire sur les mods et les missions, sans ordre de priorité imposé. Un point terminé est retiré d'ici ; s'il est publié, il passe dans le [changelog](CHANGELOG.md).

## GDC Core

- Réintégrer **Fixed Load Casualty Vehicles** : surcharge de `Vehicle_base.et` (tout véhicule peut recevoir un blessé) et script à réécrire. Le sien charge le blessé dans une place patient puis aussi dans une place passager, en validant l'action deux fois.
- Non testé automatiquement : la grenade dégoupillée qui tombe quand un joueur perd connaissance.

## GDC AR Lib

### Réduire les dépendances de l'addon

`addon.gproj` déclare TILW et Coalition VON : toute mission qui charge GDC AR Lib entraîne ces mods, même si elle n'utilise pas les fonctions concernées. Plus aucun lobby depuis la 1.6.0.

| Mod | Origine relevée dans le code |
|---|---|
| TILW | `GDC_ArtilleryFireSupportComponent` (module d'artillerie IA) : déclenchement par flag de mission ; `GDC_TILW_Lobby` (repli de `TILW_Lobby` sur le mode de jeu de base) |
| Coalition VON | `GDC_SCR_GroupsManagerComponent_SlotRadios` (radios par slot) |

### Appui feu

- Regrouper les appuis d'une mission dans une seule entité portant la liste de ses appuis. Une première tentative a été annulée le 2026-10-30 : à refaire avec Workbench fermé, code, prefab et layer changés d'un seul coup.
- Étendre le module à d'autres appuis : aérien, CAS, logistique.

### Radios par slot

- Corriger la description de `m_sGDC_LongRangeFrequency` : elle dit que les radios de véhicules sont réglées sur cette fréquence, or aucun script GDC ne le fait plus.
- Dérouler les tests sur serveur dédié (préréglages par slot, reconnexion, respawn). Ils étaient encore à faire en octobre : à confirmer.

### Sac radio avec rangement pour la longue portée CVON

Le combiné partagé de CVON (*Grab Handset* sur le dos du porteur, cordon de 3 m) exige un manpack : une radio longue portée CVON portée **et** un sac radio sur le dos, c'est-à-dire un sac portant un composant radio, même désactivé (`CVON_Manpack.IsWearingRadioBackpack`). Les sacs radio du jeu de base (AN/PRC-77, R-107M) n'ont aucun rangement : leur seul composant d'objet est `SCR_DeployableInventoryItemInventoryComponent` (point de réapparition déployable). Le FILBE radio de RHS non plus : RHS y a désactivé le rangement hérité du FILBE. La radio CVON (PRC-117, R-168 : 1,3 kg, volume 300, 10×10×10) doit donc aller ailleurs.

Prefab enfant dans GDC AR Lib, par exemple `GDC_Radio_ANPRC77_Backpack.et` (puis R-107M au besoin) :

- Couper la radio vanilla, comme les sacs « inert » de CRF : `BaseRadioComponent` et `SCR_RadioComponent` désactivés. Le sac reste reconnu par CVON.
- Remplacer le composant d'objet, sans en ajouter un second (les deux héritent d'`InventoryItemComponent`) : désactiver `SCR_DeployableInventoryItemInventoryComponent`, ajouter `SCR_UniversalInventoryStorageComponent` avec les attributs de la PRC-77 (nom, icône, poids, 2×2, `SLOT_BACKPACK`) et un `m_fMaxWeight`. Variante : `SCR_FilteredInventoryStorageComponent` limité aux radios.
- Retirer le déploiement : `SCR_RestrictedDeployableSpawnPointComponent` désactivé, actions de déploiement remplacées par celles d'un sac (ouvrir, s'équiper, ramasser).
- Garder `BaseLoadoutClothComponent`, le maillage et les sons.
- Choix à faire : rangement libre ou réservé aux radios, poids maximum.

Tests, d'abord sur Arland :

- Inventaire : s'équiper, ranger et sortir la radio, poids.
- Sac posé puis ramassé, mort du porteur : le contenu reste-t-il ?
- Radios par slot : la radio rangée dans ce sac est-elle bien réglée ?
- Serveur dédié avec deux clients : *Grab Handset*, haut-parleur du porteur.

Repli sans prefab : `m_bManpackNeedsRadioBackpack` à 0 sur `CVON_VONGameModeComponent`. Toute radio longue portée portée compte alors comme manpack, rangée dans un sac ordinaire, sans le visuel du poste dorsal.

### Filtre de notifications

Remplacer `m_bDisableNotifications` de Reforger Lobby, qui bloque toutes les notifications des joueurs vivants sauf les pings GM (400-499), dont les constantes ACE. Cette cause reste à confirmer en jeu : passer le réglage à 0 et faire prendre le pouls par un joueur non admin.

Vérifié dans le code le 04/12/2026 :

- Le filtre (`PS_M_SCR_NotificationsComponent.c`) est le même dans les deux lobbies. Seul le réglage qui l'active change : `m_bDisableNotifications` dans Community, séparé de `m_bDisableChat` ; dans le Reforger Lobby d'origine, `m_bDisableChat` seul coupe à la fois le chat et les notifications.
- ACE Medical ajoute ses résultats d'examen (`ACE_MEDICAL_PULSE_RESULT`, `ACE_MEDICAL_BLOOD_PRESSURE_RESULT`, `ACE_MEDICAL_BREATHING_RESULT`, `ACE_MEDICAL_SPO2_RESULT`) à `ENotification` sans numéro fixé. Ils tombent donc après les valeurs vanilla, hors de 400-499, et le filtre les bloque. Un admin les voit quand même : faire le test avec un joueur non admin.
- Sous le Reforger Lobby d'origine, on ne peut donc pas couper le chat sans couper les résultats ACE. Ne pas régler `m_bDisableChat` à 1, ni dans les missions ni dans un prefab GDC. Un filtre GDC qui ne masque qu'une liste est la seule façon de couper le chat (ou certaines notifications) sans casser ACE.
- Missions concernées aujourd'hui : *La course à la potion magique* (Mine) et *Olives & Dates* (Skip) règlent `m_bDisableNotifications 1`. Sous Community, leurs médecins ne verraient pas le pouls ; sous le Reforger Lobby d'origine, le réglage est ignoré (ACE fonctionne, chat ouvert). Aucune mission du dépôt ne règle l'un ou l'autre.

- D'abord, regarder en jeu ce qui s'affiche avec ce réglage à 0. `PS_GameMode_Lobby.et` règle déjà `m_iKillFeedType` à `DISABLED`, et `SCR_NotificationSenderComponent` peut couper les départs (`m_bShowPlayerLeftNotification`) : le filtre n'est peut-être plus nécessaire, ou seulement pour le reste (arrivées, factions, messages du GM).
- Si le filtre reste utile, ajouter un prefab à poser dans la mission : présent, il active le filtre ; absent, rien ne change.
- Lister les notifications masquées dans un fichier de configuration (`.conf`) : un fichier par défaut dans GDC AR Lib, remplaçable par mission. Le filtre ne bloque que ce qui est listé, donc les notifications des mods passent par défaut. `Configs/Notifications/Notifications.conf` ne convient pas : il ne décrit que l'affichage et n'a pas de champ pour masquer.
- Ne pas dépendre de Reforger Lobby. Toute mission qui utilise le filtre doit garder `m_bDisableNotifications` (Community) ou `m_bDisableChat` (Reforger Lobby d'origine) à 0, à indiquer dans la documentation.
- Laisser tout voir aux admins et aux joueurs morts ou spectateurs, avec une détection vanilla à vérifier au lobby, au briefing et en spectateur.
- Décider du sort des messages du GM (700 et plus) et de `PLAYER_TELEPORTED_SELF` (117) avec le module `GDC_Teleport`.
- Tester sur serveur dédié avec un client non admin.

### Équipages TILW des véhicules posés dans l'éditeur (après la partie du 29/11)

`TILW_VehicleCrewComponent` remarche avec GDC AR Lib 1.7.0 (`GDC_TILW_Lobby.c`, repli de `TILW_Lobby` sur le mode de jeu de base) ; la règle 4.2 de Check Mission qui l'interdisait est retirée (05/12/2026). Piège restant : loin des joueurs, l'équipage ne monte pas (IA en LOD max). Tester d'abord sur Arland si `GDC_ForceGroupActiveLODComponent` sur un groupe nommé (`m_entityName` du groupe d'équipage) suffit ; sinon, une relance de la montée. Les tireurs en `m_useIdleGroups` ont leur propre groupe.

### Tickets TILW d'une faction non déclarée

Sous les deux lobbies, `TILW_SetFactionTicketCount` (TILW 1.0.128, `TILW_PS_GameModeCoop_M.c`) range le compteur d'une faction absente de *Faction Respawn Count* du mode de jeu dans `m_mFactionRespawnCount` seulement. Cette table ne tient pas ses valeurs (`map<FactionKey, PS_FactionRespawnCount>` sans `ref`) : le compteur est détruit aussitôt, l'instruction *Edit Respawn Tickets* ne fait rien et la réapparition échoue. Une faction déclarée (0 ticket) marche (scénario `Tilw`, 05/12/2026).

Pas signalé à Til (décision du 05/12/2026 : défaut mineur, facile à contourner). Contournement :

- dire aux Mission Makers de déclarer chaque faction dont TILW change les tickets ;
- règle 4.12 de Check Mission : faite le 05/12/2026.

## GDC Mission Maker Tools

### Bibliothèques MM (« Update MM Libraries »)

- Proposer un nom à la pose d'un marqueur ou d'une zone servant de repère à un module.
- Évaluer une bibliothèque dédiée au Scenario Framework.
- Signaler à Bacon que l'addon ZU-23 ne déclare `BaconZU23_Turret_Deployed` et `Ural4320_ZU23` dans aucun catalogue de faction, seulement dans un ancien registre Game Master.

### Vérification de mission (« Check Mission »)

- Faire signaler par la supervision des mods les règles « comportement d'addon » dont l'addon a changé de version depuis leur vérification.
- Écrire le bloc 7 (pré-publication).
- Règles Scenario Framework (point Q8), proposées le 25/11/2026 à partir des cas de *Purée de poix*, à valider règle par règle avant d'écrire quoi que ce soit. Reste aussi à décider si Q8 couvre la logique vanilla ou seulement le SF.
  - 5.15 (erreur) : nom introuvable dans un champ SF qui désigne une entité (Layer Name d'un Waypoint Set, Layers With Waypoints To Cycle, Name Of Objects To Spawn On Activation, Getter par nom, Pilot Group de REAPER). Cas : trois références cassées par un renommage de layers.
  - 5.16 (avertissement) : layer `ON_TRIGGER_ACTIVATION` qu'aucune action SF ne fait apparaître.
  - 5.17 (avertissement) : flag lu par `GDC_CustomTriggerConditionsTilwFlag` et posé par aucun TILW (extension de la règle 5.8).
  - 5.18 (erreur) : action générique `SCR_ScenarioFrameworkActionToggleLights` sur un SlotAI. Elle exige un `BaseLightManagerComponent` (feux de véhicule ou de bâtiment) et sort « Light Manager Component not found ».
  - 5.19 (erreur) : TILW Assign Waypoints dont le nom désigne un véhicule (`m_setEntityNames` du spawner) au lieu de son groupe d'équipage (`TILW_CrewGroup.m_entityName`) (extension de la règle 5.11).
  - 6.8 (avertissement) : SlotAI dont les SlotWaypoints, Cycle compris, ne sont pas dans son propre layer. Cas : patrouille figée, réglée en regroupant tout dans un seul layer.
  - 6.9 (avertissement) : Waypoint Set qui ne mène à aucun SlotWaypoint ; le SlotAI se rabat sur un Defend sur place.
  - 6.10 (erreur) : Cycle sans aucun point de passage.
  - 6.11 (info) : waypoint Animation SF donné à un SlotAI de plus d'un soldat ; seul le premier est animé.
  - Écartés : l'effet de `m_bSpawnAIOnWPPos` sur les Cycles (non démontré), la lampe des IA (fiche de connaissance plutôt que règle), le facteur de perception (choix de réglage).
  - Tests : fixture `T_SF` sur Arland dans `Tools/MissionCheckTests` qui reproduit chaque piège, plus les tests unitaires en français et en anglais.
- Règle « mode de jeu Reforger Lobby sans `SCR_HintManagerComponent` » (demandée le 29/11/2026) : écartée le 05/12/2026, son diagnostic était faux. Reforger Lobby et PSCore ne remplacent pas `Prefabs/MP/Modes/GameMode_Base.et` : leur fichier de 9 lignes le complète (un composant ajouté), et le `SCR_HintManagerComponent` du jeu de base reste hérité (liste des composants du mode de jeu RL lue dans le Workbench). Le message de repli invisible de *Purée de poix* (29/11) venait plus probablement de son filtre de faction, retiré par le même correctif : sous RL, le code lobby de TILW, qui donne la faction des joueurs, n'était pas compilé (corrigé par GDC RL Fixes). À vérifier sur dédié avec un message filtré par faction.
- Fausses alertes et rapports trop vagues relevés sur *Purée de poix* (29/11/2026) :
  - 5.8 et 5.13 : reconnaître les entités GDC qui lèvent un flag TILW (`GDC_FirstShotFlagEntity`, `GDC_PlayersLostFlagEntity`, `m_sFlagName`). Leurs flags sont signalés à tort comme levés par rien.
  - 5.8 et 5.13 : ignorer un flag lu avec inversion (`m_invertTerm 1`). « NON flag jamais levé » est toujours vrai : c'est une façon voulue de déclencher un événement au départ (`PDP_NEVER_SET`).
  - 3.5 : dire quel rangement déborde et quel objet est refusé (taille, volume, poids ou type), au lieu de seulement compter les problèmes. Les textes sont déjà dans `m_aOverLimit`. Cas : une gourde 15×15×15 dans un pantalon M70 qui n'accepte que 10×10×10.
- Idée mise de côté (22/11/2026) : contrôler les indicatifs des groupes jouables dans le lobby Reforger Lobby. Chaque groupe aurait un composant `PS_GroupCallsignAssigner` (compagnie, section, groupe), un indicatif unique dans sa faction, et un `Custom name` (`m_sCustomNameSet`). Ces numéros donnent l'ordre des groupes dans le lobby et leur canal vocal de groupe. Sans le composant, l'indicatif est attribué automatiquement, dans un ordre imprévisible. À faire sans rendre MM Tools dépendant de RL (même méthode que pour le lobby TILW). Le bouton « Assign callsigns » de l'outil RL *Mission maker Tool* ne traite qu'un groupe par clic : sa boucle relit toujours la première entité sélectionnée.
- Idée à discuter (21/11/2026) : un plugin « Check Last Play » (Plugins > GDC), lancé après un Play dans le Workbench. Il lirait le `console.log` de la session (dernier dossier `logs_<date>` du profil, à vérifier d'abord par une sonde `FileIO`), ne garderait que le dernier Play et signalerait ce qu'aucun contrôle statique ne voit : « Failed move », prefab invalide, exceptions de script, erreurs TILW (`TILWMF | Error`, HitZone introuvable…), échecs d'apparition des IA sur le navmesh, entités en double. Difficulté principale : le bruit du jeu et des mods. Ne garder que les lignes qui citent la mission (entités, prefabs, scripts GDC/TILW), plus une liste de motifs connus expliqués dans la base de connaissance, le reste en simple compteur. Préférence exprimée : un plugin à part plutôt qu'un bloc 8 de Check Mission. Piste (21/11) : partir du plugin vanilla *Dedicated Server Tool* du World Editor (`SCR_DedicatedServerPlugin`, Ctrl+Shift+D), qui lance un dédié sur le monde ouvert avec les addons chargés, et les peers du PeerTool ; un plugin GDC y ajouterait `-noBackend` sur les peers, des profils fixes (logs connus) et l'analyse des logs serveur et peers. Sondes à faire d'abord : (1) le tool vanilla marche-t-il Workbench ouvert, et où vont les logs ; (2) `-adminPassword` fonctionne-t-il avec `-addons` (`#login` dans le chat, avance du lobby RL), ce qui rendrait inutile le script temporaire.

### Config du serveur (« Server Config »)

- Écrit le 05/12/2026, testé sans interface sur les 22 missions qui ont un `addons.json` : mêmes mods dans le même ordre, plus les dépendances figées des mods de mission (MinusBuildingPack pour Zimnitrita, GC_Buildings pour Gulfcoast Islands). Depuis, le plugin écrit la config serveur complète à partir du modèle `Configs/GDC MM/ServerTemplate.json`, et ces fichiers remplacent les `addons.json` des missions. Reste un essai dans le Workbench avec interface (demande d'autorisation, fenêtre du nom court, résumé).
- Limite connue : un mod qui n'apporte que des scripts (classe d'entité ou de composant sans prefab ni ressource) n'est pas repéré. Chez GDC, ces classes viennent du socle (TILW par GDC AR Lib, CVON par GDC Core).
- Missions sans header de mission, `scenarioId` resté `<SCENARIO_ID>` : Davay, Ca Flume, Gulf Coast 06b. Relancer Server Config une fois le header créé.
- Mots de passe (mis de côté le 05/12/2026) : le serveur ne les lit que dans le json (ni ligne de commande, ni variable d'environnement). Piste : fichier de secrets sur le serveur et script qui remplace les `<…>` du json de la mission (et refuse un `<…>` restant) ; liste `admins` par identifiants pour se passer du mot de passe admin. À voir avec les admins (accès direct au serveur ou panneau d'hébergeur).
- Documentation du plugin et bonne pratique des dépendances de mission (pas de dépendance en dur, terrain compris, sauf addon dédié à un terrain) : avec la doc des MM.
- Avant publication : ouvrir MM Tools dans le Workbench pour indexer `Configs/GDC MM/ServerMods.conf` (fichier écrit à la main).

## Noms des mods sans « AR »

Les TITLE des addons ont perdu « AR » (GDC Core, GDC Equipment, GDC Terrains, GDC Loadouts, GDC Mission Maker Tools) ; seul GDC AR Lib le garde, pour le distinguer de GDC_Lib d'Arma 3. Les ID de Core, Equipment, Terrains et Loadouts restent inchangés, ainsi que les dossiers. À la prochaine publication de chaque mod :

- Vérifier le champ du nom dans le dialogue de publication du Workbench (*Publish Project*) et y saisir le nouveau nom s'il affiche encore l'ancien. Core 2.3.1 et Equipment 1.1.4, publiés après le changement du `TITLE`, s'affichent toujours « GDC AR Core » et « GDC AR Equipment » sur le Workshop : le champ semble prérempli avec le nom déjà enregistré sur le Workshop, pas avec le `TITLE`.
- Prévenir les joueurs que l'ancien nom devient le nouveau, et mettre à jour le wiki.

Changer aussi l'ID d'un mod (par exemple « GDC AR Equipment » → « GDC Equipment ») est possible : le GUID, le Workshop, les dépendances, les listes de mods des serveurs et les références `{GUID}chemin` ne bougent pas. À faire au moment de la publication du mod, avec :

- **Passer les lanceurs aux GUID** dans `-addons`, qui accepte les deux (recommandé par le wiki), pour ne plus dépendre des ID : `Tools/MissionTests/run_mission_test.ps1`, `Tools/MMLibrariesTests/run_tests.py`.
- **Préfixe `$<ID>:`** : le plugin des écrans de chargement utilise `$GDC AR Core:`, à reprendre si l'ID de GDC Core change. Aucune occurrence trouvée pour Equipment.
- **Relancer *Update MM Libraries*** : l'index `Configs/MM Libraries/LibraryAddons.conf` de l'addon local des bibliothèques enregistre l'ID de chaque mod.
- **Resynchroniser le Workbench après publication** (`Tools/ModSync`) : jusque-là, la copie téléchargée garde l'ancien ID avec le même GUID que le projet local, et le Workbench peut charger l'un ou l'autre.
- Désigner le projet par son nouvel ID dans enfusion-py (ou par le chemin du `.gproj`).

## Coalition VON : fréquence de départ des radios de véhicules

L'évolution demandée dans l'[issue #42](https://github.com/CoalitionArma/Coalition-VON/issues/42) est dans CVON 3.2.4 (vérifié dans son code le 19/11/2026). La radio d'un véhicule démarre sur une fréquence choisie, et y revient à chaque key fill. Le premier réglage rempli l'emporte :

1. `m_sStartFrequency` sur `CVON_VehicleRadioComponent` (le véhicule, par exemple un réseau air pour les hélicoptères) ;
2. `m_sVehicleFrequency` sur `SCR_FactionCallsignInfo` (la faction) ;
3. `m_sVehicleFrequency` sur `CVON_FreqConfig` (la mission) ;
4. sinon, la première fréquence longue portée des canaux du poste.

À faire pour Murabat :

- Dans `Configs/Murabat_Frequencies.conf`, régler `m_sVehicleFrequency` à 48000, retirer le contournement (48000 en tête de `m_aSRFrequencies`) et remettre 31000 en premier.
- Vérifier en jeu qu'après le key fill, la radio d'un véhicule est sur 48000.

## Coalition VON : réglages du serveur (haut-parleurs)

Pendant le test du 22/11/2026, le haut-parleur d'une radio posée au sol n'a pas semblé marcher. Cause probable : sans réglage CVON dans la config du serveur ni dans la mission, CVON crée ses réglages avec `new CVON_ServerSettings()`, et les valeurs par défaut de ses `[Attribute]` ne s'appliquent pas à un objet créé ainsi : haut-parleurs, squelch, coupure en émission et relief seraient tous désactivés. Le bloc `missionHeader.m_CVON_Settings` est maintenant écrit dans `_ServerConfigs/server/server.reference.json` et dans la config de *Purée de poix* (commit `b86452f`).

- Vérifier qu'au démarrage, le log du serveur affiche « [CVON] Server settings from the server config's missionHeader ».
- Vérifier en jeu : un joueur sans la fréquence, à moins de 8 m d'une radio posée allumée, entend l'appel par le haut-parleur.
- Signaler le défaut à l'auteur de CVON : sans réglages, un serveur perd ces fonctions.

## COALITION Squad Interface : couleurs d'équipe sans effet

Partie du 22/11/2026 : cliquer sur une couleur dans le menu de groupe ne fait rien, pour tous les joueurs. Cause trouvée le 30/11/2026 (scénario `CSI` de `Tools/MissionTests`, CSI 1.9.12) : aucune machine n'a de données CSI, donc le client abandonne chaque demande sans rien dire. Le menu et le bouton marchent.

- Depuis la 1.9.0 (commit `7baba98` du 16/11), CSI enregistre les joueurs dans `CSI_PlayerDataManager.OnPlayerConnected`, un composant du mode de jeu.
- `PS_GameModeCoop.OnPlayerConnected` n'appelle pas `super`, ni dans Reforger Lobby Community, ni dans le Reforger Lobby d'origine : les composants du mode de jeu ne sont jamais prévenus d'une connexion. L'événement `GetOnPlayerConnected()` du mode de jeu, lui, est bien déclenché. GDC Core 2.7.0 contourne déjà ce défaut pour CVON (repris du pont GDC RL-CVON).
- La 1.9.2 enregistre les joueurs de la même façon : le contournement `"version": "1.9.2"` ne marche probablement pas, à vérifier en partie ou avec le scénario.

Suite :

- Correctif dans GDC Core, à décider : enregistrer les joueurs de CSI sur `GetOnPlayerConnected()`, comme GDC Core 2.7.0 le fait pour CVON. Il marche avec tous les lobbies, et le scénario `CSI` le vérifie.
- Signaler le défaut à l'auteur de Reforger Lobby Community, et ouvrir un ticket sur [le GitHub de CSI](https://github.com/CoalitionArma/Coalition-Squad-Interface) : s'abonner à `GetOnPlayerConnected()` marcherait aussi avec Reforger Lobby. Textes à faire relire avant de les publier.

## Migration vers le Reforger Lobby d'origine

Pourquoi : Reforger Lobby Community (Wayward_S0n) est figé depuis sa 1.8.23 du 29/08/2026, sans code publié : ses failles ne seront jamais corrigées. Le Reforger Lobby d'origine (Seskel) est actif, publie son code avec un peu de retard sur la branche `RamboKZ` de [JiraF4/PlayableSelector](https://github.com/JiraF4/PlayableSelector), et a corrigé ces failles, documentées dans son `PS_PlayableControllerComponent.c` (journal `[PS_AntiCheat]` des tentatives en plus). Les deux dépendent de PSCore, dont `PS_Notify.c` couvre l'écran de 11 joueurs écrits en dur.

Failles de Community (requêtes au serveur sans contrôle suffisant, vérifiées dans son code le 05/12/2026) :

| N° RL | Requête dans Community | Contrôle dans Community | Qui peut l'exploiter | Effet | Correction dans RL |
|---|---|---|---|---|---|
| BUG-110 | `RPC_GetArmaIdFromServer_Server` | aucun | tout joueur | obtenir l'identité du compte Bohemia de n'importe quel joueur (celle des listes d'admins et de bannissements) | soi-même ou admin |
| BUG-129 | `RPC_KickPlayer` | rôle ≠ `NONE` | Game Master non admin | expulser n'importe quel joueur du serveur | admin seulement |
| BUG-129 | `RPC_FactionLockSwitch` | rôle ≠ `NONE` | Game Master non admin | verrouiller ou déverrouiller les factions | admin seulement |
| BUG-129 | `RPC_SetPlayerState` | rôle ≠ `NONE` pour un autre joueur | Game Master non admin | changer l'état « prêt » d'un autre joueur | admin pour un autre joueur |
| BUG-120, BUG-129 | `RPC_ChangeFactionKey` | rôle ≠ `NONE` pour un autre joueur ; faction non validée | Game Master non admin ; tout joueur pour la faction | changer un autre joueur de faction ; fausser l'équilibrage avec une faction arbitraire | admin pour un autre joueur ; faction vérifiée |
| BUG-108 | `RPC_ForceSwitch` | aucun | tout joueur | agir sur n'importe quel joueur cible | soi-même ou admin |
| BUG-109, BUG-129 | `RPC_SetPlayerPlayable` | appelant non comparé à la cible | tout joueur | sortir de son slot un autre joueur non épinglé | soi-même ou admin, plus contrôles de nullité |

Il faut un client capable d'envoyer ces requêtes (outil de triche) : ce ne sont pas des boutons de l'interface.

### Décisions (01/12/2026)

- Cible : le Reforger Lobby d'origine (5EAF2B0473DB5A99). Coalition Lobby est remis à plus tard : il demande une étude plus approfondie.
- Le lobby est un choix de mission (les missions COE2 ne le chargent pas) : ni GDC Core ni GDC AR Lib ne l'apportent. Il est listé à la main dans la config de serveur de chaque mission Reforger Lobby, avec **PSCore, les deux avec une version fixée**, comme une paire : PSCore sort avec chaque version de RL. Place : juste après GDC Core (GDC Core → PSCore → lobby → GDC AR Lib → GDC Equipment).
- Montée de version : validée lors de la supervision des mods.

### Plan

1. Modset indépendant de Community : fait (GDC AR Lib 1.6.0 et 1.7.0, GDC Core 2.7.0 et 2.8.0, outils de test). Reste Check Mission : voir « GDC Mission Maker Tools et la migration ».
2. Voix : fait dans le dépôt, à vérifier avec des joueurs (voir « Voix » ci-dessous). Le pont GDC RL-CVON n'est plus chargé sous RL ; il reste publié pour la config de retour arrière (Community + pont + GDC Core 2.7.0).
3. Inventaire des écarts mission par mission : fait, décisions en attente (voir « Étape 3 »).
4. Corrections dans les missions ; dans leur `addons.json`, la paire PSCore + RL remplace le pont. Fait le 05/12/2026 pour les réglages du mode de jeu et les `addons.json` des 24 missions (`Tools/RLMigration/migrate_missions.py`) ; véhicules d'IA faits le 05/12/2026 : les patrouilles M1025 de Davay apparaissent au passage en partie (leur équipage descendait 18 s après une apparition avant la partie), leurs équipages montent vers +50 s, quand les joueurs approchent (IA au LOD max avant) ; l'Ural ZU-23 de Davay et l'UAZ de *Purée de poix*, sans points de passage, restent avant la partie et gardent leur équipage.
5. Tests : MissionTests avec RL, puis session joueurs sur le serveur de test.
6. Bascule du serveur (admins), message aux Mission Makers hors dépôt qui déclarent RLC (et, pour tous, charger GDC RL Fixes avec RL dans le Workbench), config Community gardée pour revenir en arrière.

Déjà vérifié sous RL 1.6.121 (`Tools/MissionTests`, `-Lobby RL`) : `Voice` 13/13, `Support` 78/78, `Teleport`, `Tilw` 21/21 (avec GDC RL Fixes : tickets et réapparition TILW), Check Mission Tests 340/340.

### À faire avant la bascule

- Publier GDC Core 2.8.0 (exige CVON 3.2.6 ou plus ; aucune config du dépôt ne fixe de version de CVON) et GDC AR Lib 1.7.0 (repli TILW).
- Publier GDC RL Fixes (`GDC_AR_ModPack/GDC_RL_Fixes`) : il contourne [RL #78](https://github.com/JiraF4/PlayableSelector/issues/78) (« NULL pointer » dans le World Editor pour les groupes « Set all characters playable ») et définit `PS_LOBBY` pour que TILW compile son code lobby (tickets, réapparition, places non prises, marqueurs). Dire aux Mission Makers de le cocher avec RL dans « Open with Addons ». Il va aussi dans la liste des mods du serveur et dans l'`addons.json` de chaque mission RL, avec RL et PSCore, avant GDC AR Lib.
- Paire à fixer dans les missions : RL 1.6.121 + PSCore 1.6.13, sauf version plus récente à l'étape 4 ; GDC RL Fixes listé avec elle, sans version fixée.
- Vérifié le 05/12/2026 sur le serveur dédié local (backend) : une dépendance listée avec une version l'emporte sur celle que déclare le mod qui en dépend (PSCore 1.6.12 listé, RL 1.6.121 qui déclare 1.6.13 : le serveur télécharge et charge 1.6.12).
- Les `addons.json` de nos missions listent la paire PSCore + RL et GDC RL Fixes depuis le 05/12/2026 (le pont en est retiré) ; `mod_supervision.py order` connaît GDC RL Fixes (règle `after_pinned`). Reste la liste globale `_ServerConfigs/addons.json`, encore sous Community. Une config de serveur qui charge GDC AR Lib sans le pont n'a plus de lobby : à vérifier avec les admins.
- Changer les dépendances de GDC RL-CVON si on le garde, et la liste `mods` des configs serveur.

### Étape 3 : écarts entre les deux lobbies (inventaire du 04/12/2026)

Fait par lecture des calques, sans Workbench : pour chaque mission, valeurs effectives du mode de jeu sous RL 1.6.121 et sous Community 1.8.23 (mission, puis prefab, puis script du lobby), groupes jouables, apparitions TILW, équipages TILW, composants du mode de jeu. Script : `scan_missions.py`, laissé dans le scratchpad de la session (temporaire) ; à reprendre dans `Tools/` s'il faut le relancer.

Périmètre (toutes les missions qui chargent Community) :

- Les nôtres, 24 : elles chargent Community par GDC RL-CVON (aucune liste ne le nomme), Davay et *Purée de poix* compris.
  - Avec fiche de mission (21) : Easy Csorgy, Entre Deux, Baie des pochons I à VI, ZFR 1 et 2, ZPR 1, 2, 3, 3b et 4, Marsoc 01, Murabat, RTB, *Purée de poix*, et deux missions rangées dans `_Tests` : *C'est plus grave* et *Simply City*.
  - Sans fiche, donc non lançables telles quelles (3) : Ca Flume, Gulf Coast 06b, Davay.
  - Hors périmètre : les fiches de test `Mission_01` et `tmp_01` ; *Appuie sur échap* (liste serveur restée, monde supprimé de la copie de travail) ; Pizza Regina et les deux addons Zimnitrita (pas de mode de jeu du lobby).
- Mine, 4 : *El Golpe Reforged* et *La Vallée Du Blanchir* (ProjectMine3), *La course à la potion magique* (ProjectMineWTF), *Operation Stoverloard* (ProjectMineWW2).
- Skip, 1 : *Olives & Dates* (SKM_MissionMaking).

Résultats :

- Les 29 missions ont le même profil : aucune ne règle un paramètre propre à RL, aucune ne modifie un composant propre au prefab Community. Les écarts viennent tous des valeurs par défaut du prefab `PS_GameMode_Lobby.et` de RL et de son script :

  | Comportement | Community | RL |
  |---|---|---|
  | Gel dur au départ (`m_iHardFreezeTime`) : joueurs immobiles, véhicules figés, dégâts et horloge suspendus | aucun | 10 s |
  | Passage automatique du briefing au jeu (`m_bStageTimerEnabled`, `m_iStageBriefingTime`) | jamais | après 10 min |
  | Places non prises à la fin du gel (`m_bRemoveRedundantUnits`) | laissées | supprimées |
  | Menu de groupe vanilla (`m_bDisableVanillaGroupMenu`) | disponible | désactivé (plus de couleurs CSI pour les chefs) |
  | Tir interdit pendant le gel (`m_bFreezeTimeShootingForbiden`) | non | oui |

- Propriétés propres à Community, ignorées par RL : `m_bEnableSpectatorLocalVoice` (ZPR 1, 2, 3 et les 8 missions au prefab TILW `PS_GameMode_Lobby_GC`), sans effet chez GDC (voix des morts par CVON et GDC Core 2.8.0) ; `m_bDisableNotifications` (Mine et Skip, voir « Filtre de notifications »).
- Les addons de Mine et de Skip **déclarent Community en dépendance** : ils l'ajoutent à toute liste de mods, donc les deux lobbies seraient chargés ensemble. Leurs missions ne passeront sous RL que s'ils republient sans cette dépendance : à leur dire, avec la règle sur `m_bDisableChat`.
- Véhicules d'IA : RL refuse le démarrage d'un moteur tant que le gel n'est pas fini (`OnBeforeEngineStart`, `PS_M_VehicleControllerComponent.c`), y compris pendant le lobby et le briefing (phase `NOT_STARTED`), sauf véhicule avec `m_bEnableMoveOnFreeze` (vérifié : vaut aussi pour un pilote IA, sauf pendant le gel dur). Le gel dur fige en plus la physique de tous les véhicules (`PS_VehicleHold.PinAll_S`). Un véhicule d'IA apparu avant la partie ne peut donc pas partir, son équipage descend (Davay : 18 s). Missions concernées : Davay (M1025 et Ural ZU-23), peut-être *Purée de poix* (UAZ PKM), *El Golpe Reforged* et *La Vallée Du Blanchir*.

Orientation donnée par tanin69 le 04/12/2026 : pas de contournement de RL dans GDC RL Fixes (un démarrage de moteur autorisé aux pilotes IA serait un pis-aller). Se conformer au fonctionnement de RL : véhicule d'IA qui roule dès le début de la partie → il apparaît au passage en GAME (repli TILW de GDC AR Lib 1.7.0) ; véhicule qui doit rouler pendant le gel → `m_bEnableMoveOnFreeze` ; caisses, objets et infanterie → pregame possible. GDC RL Fixes ne garde que la correction de RL #78.

Décisions de tanin69 (05/12/2026) : valeurs GDC écrites dans chaque mission, plutôt que remplacer le prefab de RL.

| Réglage | Valeur GDC |
|---|---|
| Gel dur (`m_iHardFreezeTime`) | 0 |
| Passage automatique du briefing à la partie (`m_bStageTimerEnabled`) | 0 : c'est le CdO qui lance la partie |
| Places non prises (`m_bRemoveRedundantUnits`) | 0 : laissées |
| Menu de groupe vanilla (`m_bDisableVanillaGroupMenu`) | 0 : conservé (couleurs CSI des chefs) |
| `m_bDisableChat` | 0 : sous RL, 1 couperait aussi les résultats ACE |

- Fait (05/12/2026) : squelette de mission (MM Tools) et règle 4.3 de Check Mission, qui compare chaque mission aux valeurs du squelette (une clé absente du lobby chargé, sous Community, est ignorée). 340/340.
- Fait (05/12/2026) : valeurs écrites dans les 24 missions par `Tools/RLMigration/migrate_missions.py` (une valeur déjà réglée par la mission serait gardée et signalée : aucune). Check Mission ne signale plus la règle 4.3 (vérifié sur Ca Flume et Marsoc 01).

### Voix

Sous RL, un joueur sans personnage vivant (lobby, briefing) parle par un proxy, avec la voix du jeu (`PS_MenuVoN`, `PS_VoNRoomsManager`) ; CVON ne transmet que pour un personnage vivant. Un mort garde son cadavre et CVON l'écoute depuis sa caméra ; GDC Core 2.8.0 surcharge le hook `CanHearWhileDead` de CVON 3.2.6 pour qu'il entende les vivants en voix directe.

| État | Voix |
|---|---|
| Lobby, briefing | Voix du jeu (proxy de RL, ses salons) et TeamSpeak dans le salon habituel du joueur : CVON n'a pas encore pris la main sur TeamSpeak |
| Partie, vivant | CVON (TeamSpeak), qui déplace le joueur dans son salon à l'apparition du personnage ; RL coupe le proxy des vivants, CVON bloque la voix du jeu |
| Mort | Parle aux autres morts par la voix du jeu (salons spectateurs de RL), inaudible des vivants ; entend les vivants autour de sa caméra, en voix directe, dès qu'elle a quitté le corps (GDC Core 2.8.0) |

Décisions :

- Supprimer le pont GDC RL-CVON au passage à RL. L'inscription des joueurs dans CVON est dans GDC Core 2.7.0 (`PS_GameModeCoop.OnPlayerConnected` n'appelle pas `super`).
- Choix A pour les premiers tests : laisser la voix du jeu de RL. La plupart des joueurs sont en activation vocale sur TeamSpeak ; une double voix n'arrive que si quelqu'un appuie sur la touche de voix du jeu (consigne : ne pas l'utiliser). Repli B si la double voix gêne : empêcher RL d'activer sa voix de menu quand CVON est présent (`PS_MenuVoN.Activate`, dans un addon qui dépend de RL), à condition que les morts puissent encore se parler entre spectateurs.
- TvT (rare, à prévoir) : avant le choix des slots, chaque camp rejoint son propre salon TeamSpeak ; au début de la partie, CVON déplace tout le monde et sépare les camps. À écrire dans la doc des admins et dans le briefing des missions TvT.
- La voix du jeu doit rester activée et audible dans les options : à dire dans la doc des joueurs.

À vérifier en séance avec joueurs :

- bascule briefing → partie : pas de moment sans voix, pas de double voix ; CVON déplace bien chaque joueur de son salon TeamSpeak habituel vers le salon CVON ;
- quelqu'un parle avec la touche de voix du jeu dans le lobby, les autres en TeamSpeak ouvert : gêne de la double voix ;
- un mort : entend-il les vivants autour de sa caméra et les autres spectateurs, est-il bien inaudible des vivants ;
- un spectateur sans cadavre (arrivé en cours de partie sans slot, ou slot supprimé) : RL lui ouvre la caméra sans personnage (`SwitchToObserver`), CVON ne lui fait entendre personne. Déduit du code, non testé. Si ça gêne : lui donner un personnage spectateur (comme Coalition Lobby), sinon l'accepter ;
- non testé : une mission sans lobby avec réapparition, où un mort qui regarde la carte de réapparition entendrait peut-être les voix autour de la caméra.

Plus tard :

- Entendre aussi la radio du vivant que le mort suit avec la caméra de RL (`AttachTo`), par l'écoute radio de CVON (`SetRadioListenTarget` côté client, `CanListenToRadios` surchargé côté serveur). Code qui utilise une classe de RL : dans un addon qui dépend de RL.
- Garder tout sur TeamSpeak : voir comment Coalition Lobby fait passer sa voix de lobby par CVON, ou demander à l'auteur de CVON.

### GDC Mission Maker Tools et la migration

L'addon ne dépend d'aucun lobby (classes désignées par leur nom). À faire si l'on passe au Reforger Lobby d'origine :

- Check Mission, règles trouvées en vérifiant *ProjectMine3* le 01/12/2026 :
  - véhicule d'IA créé avant la partie avec un équipage : fait le 05/12/2026, règle 4.11, pour un spawner TILW (`m_pregameSpawn`) dont l'équipage a des points de passage, le cas vérifié sur Davay (un équipage sans points de passage reste en place). Les slots du Scenario Framework actifs dès le chargement ne sont pas couverts (8 BRDM d'*El Golpe Reforged*, non vérifié) ;
  - groupe jouable d'un seul personnage qui porte l'objectif (le général d'*El Golpe Reforged*) : supprimé au début de la partie si personne ne le prend. Non écrite : avec la valeur GDC `m_bRemoveRedundantUnits 0` (contrôlée par la règle 4.3), les places non prises restent ; ne vaut que pour une mission qui garde la valeur de RL. Abandonnée (tanin69, 05/12/2026).

### Coalition Lobby

[COALITION Lobby](https://github.com/CoalitionArma/COALITION-Lobby) est développé par l'équipe de CVON et de CSI. Il ne dépend que du jeu de base et de CVON, intègre la voix de CVON, n'utilise pas PSCore, et son mode de jeu prévient bien les composants des connexions. Il impose en revanche un autre modèle de mission : groupes et rôles décrits par configuration (`COA_SlottingGroup`, gearscripts), avec un personnage créé à la prise du slot. Sa documentation se réduit au README. Le reste se trouve dans [Coalition Reforger Framework](https://github.com/CoalitionArma/Coalition-Reforger-Framework/tree/release/!Docs) et sur leur Discord.

À sonder avant de décider, sans toucher aux missions :

- le charger avec le modset (`-Compile`, `-Smoke`) ;
- savoir s'il accepte des soldats placés à la main, comme nos missions (`COA_SlottingManager.c`, monde de test Arland) ;
- savoir s'il peut coexister avec Reforger Lobby sur le serveur (classes `COA_` et `PS_` distinctes), pour une transition mission par mission.

Remis à plus tard le 01/12/2026 : la migration se fait vers le Reforger Lobby d'origine.

## Supervision des mods sur le serveur GDC

But : que la supervision des mods (`Tools/ModSync`, skill `gdc-mod-supervision`) ne dépende plus du PC de l'admin qui a Claude Code. Le serveur GDC fait le travail mécanique, et l'analyse finale se fait avec Claude Code ou, sans abonnement, en déposant les résultats dans claude.ai.

Le serveur dédié Linux est déjà installé, c'est notre serveur de jeu. Il sait télécharger un mod dans une version précise (champ `version` de la config), dans un dossier séparé (`-addonDownloadDir`).

- Faire tourner la supervision avec une instance à part du serveur dédié (profil, port et dossier de mods distincts), sans toucher au serveur de jeu ni à ses mods.
- Suivre les mises à jour des mods du modset et garder l'ancienne version avant chaque mise à jour, comme `before` le fait sur le PC.
- Porter sous Linux ce qui en dépend : `mod_supervision.py` et `mod_conflicts.py` (chemins `My Games`, lecteur de `.pak` d'enfusion-mcp-py), et le test de compilation (`run_mission_test.ps1 -Compile`, aujourd'hui en PowerShell avec l'exécutable Windows).
- Ne publier que des résultats compacts : `report.json`, `conflicts.json`, comparaisons des fichiers qui touchent GDC. Les mods eux-mêmes ne quittent pas le serveur.
- Écrire un skill claude.ai « analyse de supervision » qui prend ces fichiers en entrée, pour un admin sans Claude Code (plan gratuit : skills et exécution de code disponibles, sans accès au PC ni, par défaut, au réseau hors domaines approuvés).
- À vérifier avant de copier des fichiers de mods ailleurs que sur le serveur : les conditions du Workshop et les licences des mods.

## Missions

### Davay, duy na Gruwice

- Régler la durée du noir sur Zimnitrita, pour le trajet d'environ 7 km depuis la base.
- Vérifier que les IA utilisent les passerelles et échelles ajoutées, probablement absentes du navmesh de Zimnitrita.

Suite des tests automatiques (`Tools/MissionTests`) : 124 réussis et 7 échecs en temps réel le 15/11/2026 ; 118 réussis et 4 échecs le 30/11 avec Community, minuteries réduites (`-TimeScale 0.05`, 8 min au lieu de 40). Avec des minuteries réduites, les trajets des QRF ne sont plus vérifiés jusqu'au bout : relancer en temps réel avant de conclure sur les points 2 et 3.

- **M2HB de PR3 presque jamais servie** (vide le 30/11 et le 05/12 sous RL, 115 réussis et 6 échecs ; servie une fois le 04/12) : `PR3_grp` (point `PR3_WP_GetIn`, GetInNearest) ne monte pas dans `PR3_Emplacement`. Ce n'est ni la faction `US` de la composition ni le LOD des IA (les patrouilles bougent). Ajouter au test un diagnostic de PR3, comme celui des tourelles (positions des 2 hommes, distance à la M2HB, point de passage courant, LOD des agents), puis corriger.
- **Groupe « Bloc » vers `Wp_Def1` perdu** (15/11) : parti de Spawn_1 (port), il finit en 9810 / 4719 au bord de l'eau, à 920 m de son point au nord. Le chemin vers la bande nord ne passe sans doute pas par le canal : changer son point d'apparition ou lui donner un point intermédiaire.
- **QRF arrêtés** : en 10136 / 5365, à 110 m de la place Lénine (3 groupes, 15/11), et un QRF bloqué en 10166 / 4992, à 453 m de `WP_SAD1` (30/11, avec les deux lobbies). Peut-être un combat contre le PL invulnérable à l'hôtel (biais du test) : ajouter l'état de combat des groupes au test pour trancher.
- **Patrouilles immobiles** (30/11) : `Pat_Center_grp` (7 m) ou `Pied_SO_grp` (0 m) selon le lancement. À surveiller.
- **IA au départ** : 76 au lieu de 78 une fois sur trois le 30/11. À surveiller.
- Relancer le test après corrections, puis commiter la mission (renforts commités en a273edc).
- À la main (passe 3, avec des joueurs) : audio des radios, visuel (briefing, marqueurs, interface d'appui feu, fondu), passage au sous-sol de l'hôtel, difficulté, outils GM, version publiée sur un vrai serveur.

### Purée de poix

- **Vague 4 du réveil de la base** (escouade complète du bâtiment 3, 5 min après le premier tir), demandée le 29/11/2026 : deux escouades, la seconde arrivant 10 minutes après la première.
- **Demandes de fonctionnalités à BI.** Cette mission a dû écrire des scripts pour deux choses que le jeu devrait fournir :
  - **Détecter un tir d'IA sur le serveur** (l'équivalent de l'event handler « Fired » d'Arma 3). Détail ci-dessous.
  - **Compter les joueurs vivants d'une faction, sur un événement** (mort d'un joueur), pour des conditions du type « la moitié du groupe est tombée ». Ni le jeu ni le Scenario Framework ne le proposent, et TILW ne recompte qu'à l'apparition ou à la suppression d'un joueur (son écoute de `OnPlayerKilled` est en commentaire). En attendant, `GDC_PlayersLostFlagEntity` (GDC Missions) compte toutes les 5 s.
- **Détection d'un tir d'IA sur le serveur, détail.** Sur serveur dédié, aucun événement ne signale le tir d'une IA. `OnProjectileShot` (EventHandlerManagerComponent du personnage) ne concerne que les joueurs. `SCR_MuzzleEffectComponent.OnFired` ne part que sur les machines qui affichent le tir (il marche dans le Workbench, pas sur dédié). OpsTrack contourne en faisant relayer les tirs par les clients. Demander un événement serveur pour tout tir (joueur ou IA, à pied ou en tourelle), par exemple `OnProjectileShot` étendu aux IA, ou un événement sur l'arme. En attendant, `GDC_FirstShotFlagEntity` (GDC Missions) suit les munitions toutes les 0,5 s ; à remplacer par l'événement dès qu'il existe.

### Maintenance après le retrait de GameMasterFX et de RHIB

En 1.9, GameMasterFX 1.7.0 et RHIB 1.0.20 cassent la compilation des scripts. Ils ont été retirés des dépendances de GDC Core et de GDC Equipment (novembre 2026). Les missions qui les utilisent ne s'ouvrent plus correctement sans eux : les charger à part dans le Workbench pour les reprendre.

- **Entre Deux** : les RHIB `RHIB_LZ_*` (`framework.layer`) portent l'interaction « Fin de mission ». Les remplacer par un autre objet et corriger le briefing (« sur l'avant du RHIB », `briefing.layer`).
- **Gulf Coast Mission 06 et 06b** : 10 feux et 6 fumées de GameMasterFX (`build.layer`). Le terrain reste de toute façon bloqué par le navmesh de Gulfcoast.
- **Return To Babaorum** : 2 feux et 1 fumée de GameMasterFX (`items.layer`).
- Pour chaque mission, choisir entre retirer les éléments, les remplacer par des éléments du jeu de base, ou déclarer le mod comme dépendance de la mission (`addons.json`) une fois corrigé par son auteur.
- Attention : enregistrer un monde sans ces mods chargés supprime leurs prefabs des layers.

### Ressources manquantes relevées par Server Config (05/12/2026)

- **Easy Csorgy** : `{1DC01AAACFFA8B63}Prefabs/Vehicles/Tracked/BMP1/BMP1_base.et` vient d'un mod externe, absent de l'`addons.json` de la mission et des mods téléchargés sur ce PC. Trois BMP posés (`AI/AI_RUS.layer`) et un `TILW_SpawnVehicleInstruction` (`default.layer`). À ajouter à la liste de la mission (charger le mod dans le Workbench, puis relancer Server Config).
- **Marsoc 01** (très vieille mission) : `{CF0C0D7835A39A79}Character_RHS_USMC_MARSOC_Rifleman_LAT_SF.et` (`players.layer`) n'existe plus dans GDC Missions.
