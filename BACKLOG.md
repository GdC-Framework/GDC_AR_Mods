# Backlog

Travaux à faire sur les mods et les missions, sans ordre de priorité imposé. Un point terminé est retiré d'ici ; s'il est publié, il passe dans le [changelog](CHANGELOG.md).

## GDC Core

- Réintégrer **Fixed Load Casualty Vehicles** : surcharge de `Vehicle_base.et` (tout véhicule peut recevoir un blessé) et script à réécrire. Le sien charge le blessé dans une place patient puis aussi dans une place passager, en validant l'action deux fois.
- Non testé automatiquement : la grenade dégoupillée qui tombe quand un joueur perd connaissance.

## GDC AR Lib

### Réduire les dépendances de l'addon

`addon.gproj` déclare TILW et Coalition VON : toute mission qui charge GDC AR Lib entraîne ces mods, même si elle n'utilise pas les fonctions concernées. Reforger Lobby Community et PSCore ont été retirés le 01/12/2026 : aucune référence `PS_` ni ressource de ces mods dans la bibliothèque. GDC Check Mission Tests, dont les mondes de test utilisent `PS_GameModeCoop`, les déclare maintenant lui-même. Publié en 1.6.0.

| Mod | Origine relevée dans le code |
|---|---|
| TILW | `GDC_ArtilleryFireSupportComponent` (module d'artillerie IA) : déclenchement par flag de mission ; `GDC_TILW_MissionFrameworkEntity_GameStart` (relance des conditions au début de la partie) |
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

- D'abord, regarder en jeu ce qui s'affiche avec ce réglage à 0. `PS_GameMode_Lobby.et` règle déjà `m_iKillFeedType` à `DISABLED`, et `SCR_NotificationSenderComponent` peut couper les départs (`m_bShowPlayerLeftNotification`) : le filtre n'est peut-être plus nécessaire, ou seulement pour le reste (arrivées, factions, messages du GM).
- Si le filtre reste utile, ajouter un prefab à poser dans la mission : présent, il active le filtre ; absent, rien ne change.
- Lister les notifications masquées dans un fichier de configuration (`.conf`) : un fichier par défaut dans GDC AR Lib, remplaçable par mission. Le filtre ne bloque que ce qui est listé, donc les notifications des mods passent par défaut. `Configs/Notifications/Notifications.conf` ne convient pas : il ne décrit que l'affichage et n'a pas de champ pour masquer.
- Ne pas dépendre de Reforger Lobby. Toute mission qui utilise le filtre doit garder `m_bDisableNotifications` à 0, à indiquer dans la documentation.
- Laisser tout voir aux admins et aux joueurs morts ou spectateurs, avec une détection vanilla à vérifier au lobby, au briefing et en spectateur.
- Décider du sort des messages du GM (700 et plus) et de `PLAYER_TELEPORTED_SELF` (117) avec le module `GDC_Teleport`.
- Tester sur serveur dédié avec un client non admin.

### Équipages TILW des véhicules posés dans l'éditeur (après la partie du 29/11)

`TILW_VehicleCrewComponent` ne fait rien sous Reforger Lobby : son `Init()` s'arrête sur `TILW_Lobby.GetGameMode()` null (code de lobby de TILW désactivé, cf. Murabat et son contournement `TILW_PrefabSpawner`). Piste : `modded class` dans GDC AR Lib qui lit l'état du jeu vanilla et appelle `GameStateChange` (tout de suite si `m_pregameSpawn`, sinon au passage en GAME). Piège : loin des joueurs, l'équipage ne monte pas (IA en LOD max). Tester d'abord sur Arland si `GDC_ForceGroupActiveLODComponent` sur un groupe nommé (`m_entityName` du groupe d'équipage) suffit ; sinon, une relance de la montée. Les tireurs en `m_useIdleGroups` ont leur propre groupe.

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
- Règle à ajouter (demandée le 29/11/2026) : mode de jeu Reforger Lobby (`PS_GameModeCoop`) sans `SCR_HintManagerComponent`, alors que la mission envoie des messages à l'écran (`TILW_SendMessageInstruction`). Reforger Lobby et PSCore remplacent `Prefabs/MP/Modes/GameMode_Base.et` par une version sans ce composant : les messages TILW ne s'affichent alors pas, sans aucune erreur. Correctif à proposer : ajouter `SCR_HintManagerComponent "{5702B54C6CBC9D7F}" { }` à l'instance du mode de jeu (fait dans *Purée de poix*). Cas : message de repli invisible au test sur dédié du 29/11/2026.
- Fausses alertes et rapports trop vagues relevés sur *Purée de poix* (29/11/2026) :
  - 5.8 et 5.13 : reconnaître les entités GDC qui lèvent un flag TILW (`GDC_FirstShotFlagEntity`, `GDC_PlayersLostFlagEntity`, `m_sFlagName`). Leurs flags sont signalés à tort comme levés par rien.
  - 5.8 et 5.13 : ignorer un flag lu avec inversion (`m_invertTerm 1`). « NON flag jamais levé » est toujours vrai : c'est une façon voulue de déclencher un événement au départ (`PDP_NEVER_SET`).
  - 3.5 : dire quel rangement déborde et quel objet est refusé (taille, volume, poids ou type), au lieu de seulement compter les problèmes. Les textes sont déjà dans `m_aOverLimit`. Cas : une gourde 15×15×15 dans un pantalon M70 qui n'accepte que 10×10×10.
- Idée mise de côté (22/11/2026) : contrôler les indicatifs des groupes jouables dans le lobby Reforger Lobby. Chaque groupe aurait un composant `PS_GroupCallsignAssigner` (compagnie, section, groupe), un indicatif unique dans sa faction, et un `Custom name` (`m_sCustomNameSet`). Ces numéros donnent l'ordre des groupes dans le lobby et leur canal vocal de groupe. Sans le composant, l'indicatif est attribué automatiquement, dans un ordre imprévisible. À faire sans rendre MM Tools dépendant de RL (même méthode que pour le lobby TILW). Le bouton « Assign callsigns » de l'outil RL *Mission maker Tool* ne traite qu'un groupe par clic : sa boucle relit toujours la première entité sélectionnée.
- Idée à discuter (21/11/2026) : un plugin « Check Last Play » (Plugins > GDC), lancé après un Play dans le Workbench. Il lirait le `console.log` de la session (dernier dossier `logs_<date>` du profil, à vérifier d'abord par une sonde `FileIO`), ne garderait que le dernier Play et signalerait ce qu'aucun contrôle statique ne voit : « Failed move », prefab invalide, exceptions de script, erreurs TILW (`TILWMF | Error`, HitZone introuvable…), échecs d'apparition des IA sur le navmesh, entités en double. Difficulté principale : le bruit du jeu et des mods. Ne garder que les lignes qui citent la mission (entités, prefabs, scripts GDC/TILW), plus une liste de motifs connus expliqués dans la base de connaissance, le reste en simple compteur. Préférence exprimée : un plugin à part plutôt qu'un bloc 8 de Check Mission. Piste (21/11) : partir du plugin vanilla *Dedicated Server Tool* du World Editor (`SCR_DedicatedServerPlugin`, Ctrl+Shift+D), qui lance un dédié sur le monde ouvert avec les addons chargés, et les peers du PeerTool ; un plugin GDC y ajouterait `-noBackend` sur les peers, des profils fixes (logs connus) et l'analyse des logs serveur et peers. Sondes à faire d'abord : (1) le tool vanilla marche-t-il Workbench ouvert, et où vont les logs ; (2) `-adminPassword` fonctionne-t-il avec `-addons` (`#login` dans le chat, avance du lobby RL), ce qui rendrait inutile le script temporaire.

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

### Décisions (01/12/2026)

- Cible : le Reforger Lobby d'origine (5EAF2B0473DB5A99). Coalition Lobby est remis à plus tard : il demande une étude plus approfondie.
- Le lobby est un choix de mission (les missions COE2 ne le chargent pas) : ni GDC Core ni GDC AR Lib ne l'apportent. Il est listé à la main dans la config de serveur de chaque mission Reforger Lobby, avec **PSCore, les deux avec une version fixée**, comme une paire : PSCore sort avec chaque version de RL (PSCore 1.6.13 une minute après RL 1.6.119, le 30/11). Place : juste après GDC Core (GDC Core → PSCore → lobby → GDC AR Lib → GDC Equipment → GDC RL-CVON).
- Montée de version : validée lors de la supervision des mods.

Plan :

0. Cadrage : fait (décisions ci-dessus).
1. Rendre le modset indépendant de Community :
   - GDC AR Lib : fait (1.6.0).
   - GDC Core 2.7.0 : fait (02/12/2026). Il inscrit les joueurs dans CVON à la place du pont, et peut tourner avec lui (voir « Étape 2 : voix »).
   - Outils de test : faits (02/12/2026). `GDC_MissionTests` ne dépend plus d'aucun lobby ; `run_mission_test.ps1 -Lobby RL|Community` (RL par défaut) ; le scénario `Voice` remplace `RLCVON` (12/12 sous RL et sous Community). GDC Check Mission Tests est passé à RL (340/340 le 03/12/2026, avec GDC RL Fixes).
   - Check Mission : voir « GDC Mission Maker Tools et la migration ».
2. Voix : ne plus charger le pont CVON sous RL (voir « Étape 2 : voix » ci-dessous). Pour que les morts entendent les vivants : hook `CanHearWhileDead` ajouté à CVON 3.2.6 et surchargé dans GDC Core 2.8.0 (voir « Les morts n'entendent personne ») ; GDC Core 2.8.0 doit être publié avant la bascule du serveur. Le pont reste publié pour la config de retour arrière (Community + pont + GDC Core 2.7.0). Réglages par défaut du lobby et blocage des moteurs avant la partie : dans un addon qui dépend de RL (GDC Core ne peut pas les porter), si l'étape 3 le justifie.
3. Inventaire des écarts mission par mission, GDC Missions d'abord.
4. Corrections dans les missions de ce que l'adaptateur ne règle pas ; dans leur `addons.json`, la paire PSCore + RL remplace le pont.
5. Tests : MissionTests avec RL, puis session joueurs sur le serveur de test.
6. Bascule du serveur (admins), message aux Mission Makers hors dépôt qui déclarent RLC (et, pour tous, charger GDC RL Fixes avec RL dans le Workbench), config Community gardée pour revenir en arrière.

Suite immédiate :

- Fait (03/12/2026) : CVON 3.2.6, RL 1.6.121 et PSCore 1.6.13 copiés dans les addons du Workbench, avec la supervision ; RL et PSCore y entrent (`extra` dans `Tools/ModSync/supervision/config.json`). Sous RL 1.6.121 et CVON 3.2.6, le scénario `Voice` passe (12/12). La paire à fixer dans les missions est désormais RL 1.6.121 + PSCore 1.6.13, sauf version plus récente à l'étape 4.
- Fait (03/12/2026) : appui feu vérifié sous RL 1.6.121, 78/78, dont les marqueurs réservés à une faction (RL 1.6.120 a réécrit leur envoi). L'ancien lanceur `run_support_autotest.ps1` bloquait sous RL : son monde avait le mode de jeu `GameMode_Plain`, et avec RL chargé le premier client s'y figeait à l'arrivée du second (cause exacte non cherchée : nos missions ont toujours le mode de jeu du lobby). Le monde a désormais le mode de jeu du lobby et deux slots USSR, et le test passe par `run_mission_test.ps1 -Mission Support` (scénario `Support`, l'un ou l'autre lobby) ; l'ancien lanceur est supprimé.
- Fait (03/12/2026) : téléportation vérifiée de la même façon sous RL 1.6.121 et sous Community (premier joueur 10/10, second 7/7, serveur 1/1). Son monde `GDC_Teleport_AutoTest.ent` a le mode de jeu du lobby, le test passe par `run_mission_test.ps1 -Mission Teleport`, et `run_teleport_autotest.ps1` est supprimé. Les entités de test de GDC AR Lib attendent désormais le début de la partie : Community donne un corps au joueur dès le lobby.
- GDC Core 2.8.0 : fait dans le dépôt (03/12/2026), à publier. Surcharge de `CanHearWhileDead` (exige CVON 3.2.6 ou plus, aucune config du dépôt ne fixe de version de CVON). Le scénario `Voice` le vérifie : 13/13 sous RL (gains du mort d'environ 0,61) et sous Community.
- Fait (03/12/2026) : tests de Check Mission sous RL, 340/340. Ils butaient sur un défaut de RL dans le World Editor : tout groupe avec « Set all characters playable » coché (nos prefabs `Group_*_P.et`, 53 fichiers de missions) provoque un « NULL pointer » dans `PS_M_SCR_AIGroup.c:22` à l'ouverture du monde, et ses soldats n'apparaissent pas dans l'éditeur. En jeu, rien. Défaut ancien (code de RL inchangé depuis 2024), corrigé dans Community seulement. Signalé : [RL #78](https://github.com/JiraF4/PlayableSelector/issues/78). Contournement : nouvel addon GDC RL Fixes (`GDC_AR_ModPack/GDC_RL_Fixes`, dépend de RL), chargé par les deux outils de test.
- GDC RL Fixes : à publier, puis dire aux Mission Makers de le cocher avec RL dans « Open with Addons » (les missions ne déclarent pas leurs mods). Inutile dans les listes des serveurs. Le retirer quand RL #78 sera corrigé.
- Vérifier sur le serveur dédié local qu'une dépendance listée avec une version l'emporte sur la dernière version.
- Les 21 `addons.json` de nos missions gardent le lobby apporté par le pont (GDC AR Lib ne l'apporte plus depuis sa 1.6.0) : ils recevront la paire PSCore + RL, avec leur version, lors de la mise à jour de chaque mission (étape 4). Une config de serveur qui charge GDC AR Lib sans le pont n'a plus de lobby : à vérifier avec les admins.

### Étape 2 : voix (analyse du 01/12/2026)

Avec Community, chaque joueur gardait un corps pendant le lobby et le briefing : CVON portait toute la voix, et le pont faisait passer les salons de Community dans CVON. Le lobby d'origine a supprimé ces corps (1.6.105) : sans personnage vivant (lobby, briefing, mort), un joueur parle par un proxy, avec la voix du jeu (`PS_MenuVoN`, `PS_VoNRoomsManager`). CVON ne transmet que pour un personnage vivant (`ActivateCVON`), et ne fait rien sans personnage : il ne peut pas porter la voix du lobby, quel que soit le pont. Avant la partie, le joueur ne contrôle rien : il ne prend son personnage qu'au passage en GAME (`ApplyPlayable`), et le proxy de voix est une entité à part qu'il ne contrôle pas. La sonde du 02/12 sur les morts (plus bas) ne change donc rien au lobby ni au briefing.

Un mort, lui, garde un personnage. RL ne supprime pas son cadavre : sans réapparition, `SwitchToInitialEntity` libère son slot et ouvre la caméra spectateur, mais le joueur contrôle toujours son cadavre (le moteur ne sait pas mettre le contrôle à nul). Seuls les personnages des slots non pris ou fermés par un admin sont supprimés (`RemoveRedundantUnits`). Pour CVON, le mort reste donc dans le salon CVON, et CVON place son écoute à la caméra dès qu'elle quitte le corps (`IsCameraDetachedFromBody`). Mais CVON coupe tout le son d'un auditeur dont le personnage est mort (voir « Les morts n'entendent personne » plus bas) : le mort n'entend pas les vivants, et ne peut pas leur parler.

Les deux systèmes se passent donc le relais :

| État | Voix |
|---|---|
| Lobby, briefing | Voix du jeu (proxy de RL, ses salons) et TeamSpeak dans le salon habituel du joueur : CVON n'a pas encore pris la main sur TeamSpeak |
| Partie, vivant | CVON (TeamSpeak), qui déplace le joueur dans son salon à l'apparition du personnage ; RL coupe le proxy des vivants, CVON bloque la voix du jeu |
| Mort | Parle aux autres morts par la voix du jeu (salons spectateurs de RL), inaudible des vivants ; entend les vivants autour de sa caméra, en voix directe, dès qu'elle a quitté le corps (GDC Core 2.8.0) |

Décisions :

- Supprimer le pont GDC RL-CVON au passage à RL : la coupure de la voix de Community et le passage des salons dans CVON n'ont plus d'objet.
- Fait dans GDC Core 2.7.0 (02/12/2026, `GDC_CVON_VONGameModeComponent_PlayerRegistration.c`) : l'inscription des joueurs dans CVON, reprise du pont. `PS_GameModeCoop.OnPlayerConnected` n'appelle pas `super` (Community comme RL), CVON n'inscrit donc pas les joueurs (`m_aPlayerIds`, numéro TeamSpeak, volume) : le numéro TeamSpeak envoyé par chaque client n'est jamais enregistré, les voix partent avec le client 0 et personne ne serait entendu en partie. Le code n'utilise aucune classe du lobby. Il saute un joueur déjà inscrit : c'est indispensable, car le `OnPlayerConnected` de CVON ne vérifie pas les doublons. GDC Core et le pont tournent donc ensemble sans inscrire deux fois un joueur ; le scénario `RLCVON` l'a vérifié (10 vérifications réussies sous Community), `Voice` le vérifie désormais sous les deux lobbies. Le correctif de CSI (même défaut) irait au même endroit.
- Choix A pour les premiers tests : laisser la voix du jeu de RL. La plupart des joueurs sont en activation vocale sur TeamSpeak : dans le lobby et au briefing, ils se parlent par TeamSpeak dans leur salon habituel, et une double voix n'arrive que si quelqu'un appuie sur la touche de voix du jeu (consigne : ne pas l'utiliser). Repli B si la double voix gêne : empêcher RL d'activer sa voix de menu quand CVON est présent (`PS_MenuVoN.Activate`, quelques lignes dans un addon qui dépend de RL), à condition que les morts puissent encore se parler entre spectateurs.
- TvT (rare, jamais joué sur Reforger, à prévoir) : avant le choix des slots, chaque camp rejoint son propre salon TeamSpeak (un salon par faction sur le serveur TeamSpeak GDC) ; au début de la partie, CVON déplace tout le monde dans son salon et sépare les camps (proximité, radios chiffrées par faction). À écrire dans la doc des admins et dans le briefing des missions TvT.
- Conséquence pour les joueurs : la voix du jeu doit rester activée et audible dans les options. À dire dans la doc des joueurs.

À vérifier en séance avec joueurs :

- bascule briefing → partie : pas de moment sans voix, pas de double voix ; CVON déplace bien chaque joueur de son salon TeamSpeak habituel vers le salon CVON ;
- quelqu'un parle avec la touche de voix du jeu dans le lobby, les autres en TeamSpeak ouvert : gêne de la double voix ;
- un mort : entend-il les autres spectateurs, est-il bien inaudible des vivants ;
- un spectateur sans cadavre (arrivé en cours de partie sans prendre de slot, ou dont le slot a été supprimé) : au passage en GAME, RL lui ouvre la caméra spectateur sans personnage (`ApplyPlayable` → `SwitchToObserver`). Il ne contrôle rien, donc CVON ne lui fait entendre personne, comme à un mort, et le hook demandé ne le couvrirait pas ; il ne parle et n'écoute que les autres spectateurs, par la voix du jeu. Déduit du code, non testé. Si ça gêne : lui donner un personnage spectateur (comme Coalition Lobby), sinon l'accepter ;
- pistes pour garder tout sur TeamSpeak plus tard : comment Coalition Lobby fait passer sa voix de lobby par CVON (même équipe, crochets prévus dans CVON), ou demande à l'auteur de CVON.

Sonde du 02/12/2026 (serveur dédié local et 2 clients sur Arland, RL 1.6.118, CVON 3.2.4, réglages de serveur par défaut ; scénario temporaire, non versé au dépôt) : le joueur 2 meurt à la base, le joueur 1 est envoyé à 2264 m de son cadavre. Résultats :

- le mort contrôle bien son cadavre (mort), et CVON l'écoute depuis la caméra ;
- caméra du mort près du joueur 1, sans rien ajouter : le joueur 1 est transmis au client du mort, et CVON a pour lui une entrée de voix directe ; une UAZ témoin à 1945 m du cadavre, loin de la caméra, n'est pas transmise ;
- caméra déplacée vers l'UAZ témoin : l'UAZ est transmise, le joueur 1 ne l'est plus ;
- une UAZ près du cadavre reste transmise tout du long ;
- mais dans `VONData.json` (ce que CVON écrit pour le plugin TeamSpeak), l'entrée du joueur 1 a des gains de 0,0 sur le client du mort, contre 0,3 à 0,7 quand les deux joueurs étaient vivants côte à côte.

Le moteur transmet donc à chaque client ce qui entoure sa caméra et ce qui entoure l'entité qu'il contrôle. Le commentaire de RL selon lequel les spectateurs ne voient que ce qui entoure leur cadavre est faux. `RplComponent.InsertMPObserver` n'a rien apporté de visible : la caméra suffit. Tout est prêt pour que le mort entende les vivants depuis sa caméra, sauf le gain.

#### Les morts n'entendent personne

Dans `SCR_VONController.WriteJSON` (CVON 3.2.4), la première condition du calcul des gains coupe tout le son si le personnage de l'auditeur est mort (« Cuts off all incoming audio, cause we're dead »), avant tout hook. Ce n'est configurable ni côté serveur ni côté joueur. C'est une régression de RL : sous Community, le mort contrôle un personnage vivant (`Prefabs/InitialPlayer_Version2.et`) placé à sa caméra, la coupure ne joue pas et il entend les vivants (gains d'environ 0,56 mesurés par le scénario `Voice` le 02/12/2026, contre 0 sous RL).

- Pourquoi elle existe : ajoutée par l'auteur d'origine (« Mega Update », 30/08/2025). Dans Coalition Lobby, un mort reçoit vite un personnage spectateur vivant (`COA_SpectatorCharacter`), et la coupure ne joue que pendant ce court instant ; dans les modes avec réapparition (Conflict), elle évite d'entendre le combat autour de son corps depuis l'écran de mort. Sous RL, le mort garde son cadavre : la coupure devient permanente.
- CVON prévoit pourtant l'écoute d'un mort depuis sa caméra : position d'écoute, gains directs, pas d'étouffement pour une caméra libre, et le commentaire de `IsCameraDetachedFromBody` cite « a dead player's camera ».
- Fait dans CVON 3.2.6 (02/12/2026) : le hook `CanHearWhileDead(int playerId, CVON_VONContainer container)`, faux par défaut, testé dans cette seule condition. Aucun effet pour qui ne le surcharge pas ; l'entrée passée en paramètre laisse l'addon choisir voix directe et/ou radio. Proposé par notre PR [CoalitionArma/Coalition-VON#50](https://github.com/CoalitionArma/Coalition-VON/pull/50), acceptée et publiée par tanaaKa le jour même ; testé avant sur une copie patchée de CVON 3.2.4 (gains d'environ 0,55 pour le mort).
- Fait dans GDC Core 2.8.0 (03/12/2026, `GDC_SCR_VONController_DeadHearing.c`) : le hook laisse passer la voix directe, hors interphone, tant que la caméra est à plus de 30 m du corps (`IsCameraDetachedFromBody`, le seuil de CVON). Pas les radios ni les haut-parleurs, et rien autour du cadavre tant que la caméra reste dessus. Non testé : une mission sans lobby avec réapparition, où un mort qui regarde la carte de réapparition entendrait peut-être les voix autour de la caméra.
- Plus tard (fonctionnalité pour les joueurs) : entendre aussi la radio du vivant que le mort suit avec la caméra de RL (`AttachTo`), par l'écoute radio de CVON (`SetRadioListenTarget` côté client, `CanListenToRadios` surchargé côté serveur : auditeur mort, cible vivante). Code qui utilise une classe de RL : dans un addon qui dépend de RL. Les entrées radio passent par la même coupure : le hook est nécessaire.
- Leçon : une sonde de la voix doit lire les gains écrits pour le plugin (`VONData.json`), pas seulement les entrées de `m_aLocalEntries`.

### État des lieux : Reforger Lobby Community

Reforger Lobby Community (Wayward_S0n) est un fork, figé depuis sa 1.8.23 du 29/08/2026 (compilée pour le jeu 1.8), sans code publié. Il a deux failles : tout client peut obtenir l'identifiant d'un autre joueur, et tout joueur ayant un rôle peut en expulser un autre. Le Reforger Lobby d'origine (Seskel) est très actif (1.6.118 du 30/11/2026). Son code est publié, avec un peu de retard, sur la branche `RamboKZ` de [JiraF4/PlayableSelector](https://github.com/JiraF4/PlayableSelector), et il a corrigé ces failles. Les deux dépendent de PSCore, qui cache une liste noire : `PS_Notify.c` couvre l'écran des joueurs dont l'identité figure parmi 11 identifiants écrits en dur.

### Essai du Reforger Lobby d'origine (1.6.118, 30/11/2026)

Fait sur des copies de test, sans toucher au dépôt : `-Compile`, `-Smoke`, scénarios CSI, Davay et *Purée de poix* accélérés (`-TimeScale 0.05`), Gulf Coast 01 en serveur seul. Tout compile et démarre, sauf le pont GDC RL-CVON. Celui-ci s'appuie sur la voix du lobby propre à Community (salons, touches `LobbyVoN*`), que la version d'origine a remplacée par un autre système : il serait à réécrire, ou à supprimer si cette voix fonctionne avec CVON (à essayer avec TeamSpeak).

Les écarts constatés viennent des réglages par défaut du prefab `PS_GameMode_Lobby.et` de la 1.6.118, que Community laisse à 0 :

| Réglage | Effet constaté |
|---|---|
| Moteurs refusés jusqu'à la fin du gel (`OnBeforeEngineStart`, sauf `m_bEnableMoveOnFreeze` sur le véhicule) | Davay : les équipages des patrouilles `Pat_Nord` et `Pat_Ouest` descendent 18 s après leur apparition et patrouillent à pied |
| `m_bRemoveRedundantUnits 1` : slots non pris supprimés à la fin du gel | Davay : le fusilier non joué qui sert de cobaye au test de l'appui feu disparaît |
| `m_iFreezeTime` 120 s, gel dur 10 s, tir interdit pendant le gel | *Purée de poix* : la partie démarre une minute plus tard sur l'horloge du jeu (brouillard levé à 7:01) |
| `m_bDisableVanillaGroupMenu 1` | plus de menu de groupe, donc plus de couleurs CSI pour les chefs |

RL 1.6.118 ne définit pas `PS_LOBBY` (seul Community le fait, `PS_Define.c` ; vérifié sur ses 196 scripts le 02/12/2026) : le code `#ifdef PS_LOBBY` de TILW reste inactif sous RL, comme il l'est déjà sous Community (TILW compile avant le lobby). Rien ne change par rapport à aujourd'hui.

Deux propriétés réglées par nos missions n'existent que dans Community et seraient ignorées : `m_bEnableSpectatorLocalVoice` (5 missions, dont le prefab TILW `PS_GameMode_Lobby_GC`) et `m_bDisableNotifications` (1 mission). À changer aussi : les dépendances de GDC RL-CVON, `GDC_MissionTests` et GDC Check Mission Tests, la liste `mods` des configs serveur et les lanceurs de tests. GDC AR Lib ne dépend plus d'aucun lobby depuis sa 1.6.0.

### GDC Mission Maker Tools et la migration

L'addon ne dépend d'aucun lobby (classes désignées par leur nom). À faire si l'on passe au Reforger Lobby d'origine :

- Squelette de mission (`Configs/GDC MM/MissionSkeleton.conf`) : remplacer le nom affiché `m_sAddon "Reforger Lobby Community"` (mode de jeu et briefing ; les prefabs et leurs GUID sont les mêmes dans les deux lobbies). Selon l'arbitrage des réglages par défaut, ajouter aux valeurs du mode de jeu ceux du lobby d'origine (`m_bStageTimerEnabled`, qui fait passer le briefing à la partie au bout de 10 min, `m_bRemoveRedundantUnits`…) : ne vaut que pour les nouvelles missions.
- Fait (03/12/2026) : règle 3.1 (groupe jouable) vérifiée avec RL 1.6.121 ; elle ne compte pas les personnages rendus jouables un par un, que les MM de GDC n'utilisent pas (un prefab par classe de soldat). Anarchy Map Markers n'est plus utilisé par GDC jusqu'à nouvel ordre : retiré de la règle 2.4 (liste des addons exclus vide) et de la config du serveur dédié local.
- Check Mission, nouvelles règles possibles, trouvées en vérifiant *ProjectMine3* le 01/12/2026 :
  - véhicule d'IA créé avant la partie avec un équipage (`TILW_PrefabSpawner` avec `m_pregameSpawn`, ou slot du Scenario Framework, actif dès le chargement du monde) : son moteur est refusé jusqu'au début de la partie, l'équipage descend (8 BRDM dans *El Golpe Reforged*) ;
  - groupe jouable d'un seul personnage qui porte l'objectif (le général d'*El Golpe Reforged*) : supprimé au début de la partie si personne ne le prend.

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

- **M2HB de PR3 jamais servie** (toujours le 30/11) : `PR3_grp` (point `PR3_WP_GetIn`, GetInNearest) ne monte pas dans `PR3_Emplacement`. Ce n'est ni la faction `US` de la composition ni le LOD des IA (les patrouilles bougent). Ajouter au test un diagnostic de PR3, comme celui des tourelles (positions des 2 hommes, distance à la M2HB, point de passage courant, LOD des agents), puis corriger.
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
