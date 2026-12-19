# Backlog

Travaux à faire sur les mods et les missions, sans ordre de priorité imposé. Un point terminé est retiré d'ici ; s'il est publié, il passe dans le [changelog](CHANGELOG.md).

## Migration vers le Reforger Lobby d'origine

Contexte, décisions et faits vérifiés : [Tools/RLMigration/README.md](Tools/RLMigration/README.md).

### Avant la bascule

- Publier GDC Missions (Core 2.8.0, Lib 1.7.1, RL Fixes 1.0.0 et MM Tools 1.1.0 publiés le 09/12/2026). D'abord trier les changements non commités de la copie de travail, et ne plus publier `.vscode/settings.json`.
- Reforger Lobby 1.6.122 est sorti (vu le 09/12/2026) ; les configs serveur fixent la 1.6.121. Valider la paire RL et PSCore à la prochaine supervision des mods, puis relancer Server Config sur les missions.
- Séance de test avec des joueurs sur le serveur de test :
  - bascule briefing → partie : pas de moment sans voix, pas de double voix ; CVON déplace chaque joueur de son salon TeamSpeak habituel vers le salon CVON ;
  - quelqu'un parle avec la touche de voix du jeu dans le lobby, les autres en TeamSpeak ouvert : gêne de la double voix ;
  - un mort entend les vivants autour de sa caméra et les autres spectateurs, et reste inaudible des vivants ;
  - un spectateur sans cadavre (arrivé sans slot, ou slot supprimé) : CVON ne lui fait probablement entendre personne (déduit du code). Si ça gêne : lui donner un personnage spectateur, sinon l'accepter ;
  - couleurs d'équipe de CSI : le chef change la couleur d'un membre par le menu de groupe, un membre change la sienne (GDC Core 2.8.0) ;
  - un message TILW filtré par faction s'affiche bien (sous RL, la faction des joueurs vient du code lobby de TILW, compilé grâce à GDC RL Fixes).
- Missions sans header, `scenarioId` resté `<SCENARIO_ID>` : Davay, Ca Flume, Gulf Coast 06b. Créer le header puis relancer Server Config.
- Admins :
  - bascule du serveur ;
  - garder une config Community pour revenir en arrière (Community + pont GDC RL-CVON + GDC Core 2.7.0 fixé) ;
  - mots de passe (mis de côté le 05/12/2026) : le serveur ne les lit que dans le json. Piste : fichier de secrets sur le serveur et script qui remplace les `<…>` du json de la mission (et refuse un `<…>` restant) ; liste `admins` par identifiants pour se passer du mot de passe admin ;
  - vérifier qu'aucune config serveur ne charge GDC AR Lib sans lobby.
- Ne pas toucher à GDC RL-CVON (ni ses dépendances, ni le retirer) tant que des missions restent sous Community. La config serveur d'*El Golpe Reforged* (Mine) charge GDC Core, GDC RL-CVON, GDC AR Lib, ProjectMine3 et OpsTrack sans version : c'est le pont qui apporte Community et CVON. Ne pas y fixer non plus CVON sous 3.2.6 (GDC Core 2.8.0 ne compilerait pas).

### Messages et documentation

- Mine et Skip : leurs addons déclarent Community, ce qui empêche leurs missions de passer sous RL. Les republier sans cette dépendance, avec les réglages GDC du mode de jeu (dont `m_bDisableChat` à 0). ProjectMine3 1.5.10 (09/12/2026) dépend toujours de Community.
- Tous les Mission Makers :
  - cocher GDC RL Fixes avec RL dans « Open with Addons », jamais avec Community (deux lobbies : le jeu ne démarre pas) ;
  - écrire la config serveur avec Server Config (une mission sous Community est refusée : elle garde sa config) ;
  - déclarer dans *Faction Respawn Count* chaque faction dont TILW change les tickets.
- Doc des joueurs : la voix du jeu reste activée et audible dans les options ; ne pas utiliser sa touche de voix.
- Doc des admins et briefing des missions TvT : chaque camp dans son propre salon TeamSpeak avant le choix des slots.

### Plus tard

- Si la double voix gêne : empêcher RL d'activer sa voix de menu quand CVON est présent (`PS_MenuVoN.Activate`, addon qui dépend de RL), à condition que les morts puissent encore se parler.
- Faire entendre au mort la radio du vivant qu'il suit avec la caméra de RL (`AttachTo`), par l'écoute radio de CVON (`SetRadioListenTarget` côté client, `CanListenToRadios` côté serveur), dans un addon qui dépend de RL.
- Tout garder sur TeamSpeak : voir comment Coalition Lobby fait passer sa voix de lobby par CVON, ou demander à l'auteur de CVON.
- Non testé : une mission sans lobby avec réapparition, où un mort qui regarde la carte de réapparition entendrait peut-être les voix autour de la caméra.
- [Coalition Lobby](https://github.com/CoalitionArma/COALITION-Lobby) (équipe de CVON et CSI : voix CVON intégrée, pas de PSCore, mode de jeu qui prévient les composants des connexions ; groupes et rôles décrits par configuration). Sonder sans toucher aux missions : le charger avec le modset (`-Compile`, `-Smoke`), voir s'il accepte des soldats placés à la main (`COA_SlottingManager.c`), et s'il peut coexister avec RL (classes `COA_` et `PS_` distinctes) pour une transition mission par mission. Doc : README, [Coalition Reforger Framework](https://github.com/CoalitionArma/Coalition-Reforger-Framework/tree/release/!Docs), leur Discord.

## GDC Core

- Réintégrer **Fixed Load Casualty Vehicles** : surcharge de `Vehicle_base.et` (tout véhicule peut recevoir un blessé) et script à réécrire. Le sien charge le blessé dans une place patient puis aussi dans une place passager, en validant l'action deux fois.
- Non testé automatiquement : la grenade dégoupillée qui tombe quand un joueur perd connaissance.
- Retirer les 14 écrans de chargement de mission restants (`UI/MissionLoadingScreens/`, png + edds + meta) après avoir prévenu les MM. Depuis le 19/12/2026, les missions de tanin69 pointent vers des copies dans GDC Missions (nouveaux GUID) ; les écrans restent dans Core pour les missions construites hors du dépôt, qui perdront leur écran au retrait. Les 5 écrans que n'utilisait aucune mission du dépôt ont déjà été supprimés.

## GDC AR Lib

### Réduire les dépendances de l'addon

`addon.gproj` déclare TILW et Coalition VON : toute mission qui charge GDC AR Lib entraîne ces mods, même si elle n'utilise pas les fonctions concernées.

| Mod | Origine relevée dans le code |
|---|---|
| TILW | `GDC_ArtilleryFireSupportComponent` (module d'artillerie IA) : déclenchement par flag de mission |
| Coalition VON | `GDC_SCR_GroupsManagerComponent_SlotRadios` (radios par slot) |

### Appui feu

- Regrouper les appuis d'une mission dans une seule entité portant la liste de ses appuis. Une première tentative a été annulée le 2026-10-30 : à refaire avec Workbench fermé, code, prefab et layer changés d'un seul coup.
- Étendre le module à d'autres appuis : aérien, CAS, logistique.

### Radios par slot

- Corriger la description de `m_sGDC_LongRangeFrequency` : elle dit que les radios de véhicules sont réglées sur cette fréquence, or aucun script GDC ne le fait plus.
- Dérouler les tests sur serveur dédié (préréglages par slot, reconnexion, respawn). Ils étaient encore à faire en octobre : à confirmer.

### Sac radio avec rangement pour la longue portée CVON

Le combiné partagé de CVON (*Grab Handset* sur le dos du porteur, cordon de 3 m) exige un manpack : une radio longue portée CVON portée **et** un sac radio sur le dos, c'est-à-dire un sac portant un composant radio, même désactivé (`CVON_Manpack.IsWearingRadioBackpack`). Les sacs radio du jeu de base (AN/PRC-77, R-107M) n'ont aucun rangement : leur seul composant d'objet est `SCR_DeployableInventoryItemInventoryComponent` (point de réapparition déployable). Le FILBE radio de RHS non plus. La radio CVON (PRC-117, R-168 : 1,3 kg, volume 300, 10×10×10) doit donc aller ailleurs.

Prefab enfant dans GDC AR Lib, par exemple `GDC_Radio_ANPRC77_Backpack.et` (puis R-107M au besoin) :

- Couper la radio vanilla, comme les sacs « inert » de CRF : `BaseRadioComponent` et `SCR_RadioComponent` désactivés. Le sac reste reconnu par CVON.
- Remplacer le composant d'objet, sans en ajouter un second (les deux héritent d'`InventoryItemComponent`) : désactiver `SCR_DeployableInventoryItemInventoryComponent`, ajouter `SCR_UniversalInventoryStorageComponent` avec les attributs de la PRC-77 (nom, icône, poids, 2×2, `SLOT_BACKPACK`) et un `m_fMaxWeight`. Variante : `SCR_FilteredInventoryStorageComponent` limité aux radios.
- Retirer le déploiement : `SCR_RestrictedDeployableSpawnPointComponent` désactivé, actions de déploiement remplacées par celles d'un sac (ouvrir, s'équiper, ramasser).
- Garder `BaseLoadoutClothComponent`, le maillage et les sons.
- Choix à faire : rangement libre ou réservé aux radios, poids maximum.

Tests, d'abord sur Arland : inventaire (s'équiper, ranger et sortir la radio, poids) ; sac posé puis ramassé, mort du porteur ; radio rangée réglée par les radios par slot ; sur dédié avec deux clients, *Grab Handset* et haut-parleur du porteur.

Repli sans prefab : `m_bManpackNeedsRadioBackpack` à 0 sur `CVON_VONGameModeComponent`. Toute radio longue portée portée compte alors comme manpack, rangée dans un sac ordinaire, sans le visuel du poste dorsal.

### Filtre de notifications

Le réglage `m_bDisableNotifications` (Community) ou `m_bDisableChat` (RL) des lobbies bloque toutes les notifications des joueurs vivants sauf les pings GM (400-499), dont les résultats d'examen ACE (ajoutés à `ENotification` sans numéro fixé). Sous RL, on ne peut donc pas couper le chat sans couper ACE. Un filtre GDC qui ne masque qu'une liste serait la seule façon de le faire.

- D'abord, regarder en jeu ce qui s'affiche avec le réglage à 0. `PS_GameMode_Lobby.et` règle déjà `m_iKillFeedType` à `DISABLED`, et `SCR_NotificationSenderComponent` peut couper les départs (`m_bShowPlayerLeftNotification`) : le filtre n'est peut-être plus nécessaire.
- Si le filtre reste utile : un prefab à poser dans la mission (présent, il active le filtre) ; liste des notifications masquées dans un `.conf`, un par défaut dans GDC AR Lib, remplaçable par mission ; ne bloquer que ce qui est listé ; ne pas dépendre du lobby.
- Laisser tout voir aux admins et aux joueurs morts ou spectateurs (détection vanilla à vérifier au lobby, au briefing et en spectateur).
- Décider du sort des messages du GM (700 et plus) et de `PLAYER_TELEPORTED_SELF` (117) avec le module `GDC_Teleport`.
- Tester sur serveur dédié avec un client non admin (un admin voit les résultats ACE malgré le filtre).

### Équipages TILW loin des joueurs

Loin des joueurs, l'équipage d'un véhicule TILW ne monte pas (IA en LOD max). Tester d'abord sur Arland si `GDC_ForceGroupActiveLODComponent` sur un groupe nommé (`m_entityName` du groupe d'équipage) suffit ; sinon, une relance de la montée. Les tireurs en `m_useIdleGroups` ont leur propre groupe.

## GDC Mission Maker Tools

### Bibliothèques MM (« Update MM Libraries »)

- Proposer un nom à la pose d'un marqueur ou d'une zone servant de repère à un module.

### Loadout Editor

- Tenir compte de `Enabled 0` sur les lots d'inventaire (`ItemsInitConfigurationItem`) : à la lecture (`ReadEntries`, `GDC_LoadoutPrefabIO.c`), ignorer un lot coupé ; à l'écriture, ne jamais mettre d'objets dans un lot coupé. Constaté le 19/12/2026 sur *Le maquis de Tyrone* (alors *Winter is coming*) : le prefab enfant coupe les lots hérités et déclare les siens ; l'éditeur a compté les deux, affiché un faux débordement, et « Fix overflow » a supprimé les lots du prefab et versé leur contenu dans les lots coupés (loadout du SL à moitié vide).

### Configuration serveur (« Server Config »)

- Repérer les mods qui remplacent des fichiers du jeu sur place. Le plugin ne retient que les mods dont la mission référence un fichier. Or un terrain qui remplace le monde du jeu (Winter Everon remplace `worlds/Eden/Eden.ent`) ou un mod qui remplace des prefabs de base (FIA US USSR Winter Uniforms remplace les soldats FIA et USSR) ne laissent dans la mission que des chemins du jeu. Constaté le 19/12/2026 sur *Le maquis de Tyrone* : le json n'avait ni le terrain (le serveur aurait chargé l'Everon sans neige) ni les uniformes FIA ; ajoutés à la main, avec Zagoria 89 Winter Uniforms en dépendance. Piste : pour chaque chemin du jeu référencé (le monde parent compris), chercher les mods chargés dans le Workbench qui le remplacent.

### Vérification de mission (« Check Mission »)

- Tester en jeu Anarchy Map Markers & Drawings (2.0.26) avec Reforger Lobby (1.6.121) : les deux modifient `SCR_MapMarkersUI` (RL : touche rapide, double-clic, phases où l'on peut poser) et le menu radial de la carte. Selon le résultat, retirer Anarchy de la règle 2.4 (avertissement « possible incompatibilité avec Reforger Lobby », remis le 09/12/2026) ou décrire le conflit dans sa fiche `gdc-excluded-addons`.
- Faire signaler par la supervision des mods les règles « comportement d'addon » dont l'addon a changé de version depuis leur vérification.
- Fausse alerte relevée sur *Purée de poix* (29/11/2026), 5.8 et 5.13 : reconnaître les entités GDC qui lèvent un flag TILW (`GDC_FirstShotFlagEntity`, `GDC_PlayersLostFlagEntity`, `m_sFlagName`).
- Règles Scenario Framework (point Q8), proposées le 25/11/2026 à partir des cas de *Purée de poix*, à valider règle par règle avant d'écrire quoi que ce soit. Reste aussi à décider si Q8 couvre la logique vanilla ou seulement le SF.
  - 5.15 (erreur) : nom introuvable dans un champ SF qui désigne une entité (Layer Name d'un Waypoint Set, Layers With Waypoints To Cycle, Name Of Objects To Spawn On Activation, Getter par nom, Pilot Group de REAPER).
  - 5.16 (avertissement) : layer `ON_TRIGGER_ACTIVATION` qu'aucune action SF ne fait apparaître.
  - 5.17 (avertissement) : flag lu par `GDC_CustomTriggerConditionsTilwFlag` et posé par aucun TILW.
  - 5.18 (erreur) : action `SCR_ScenarioFrameworkActionToggleLights` sur un SlotAI (exige un `BaseLightManagerComponent`).
  - 5.19 (erreur) : TILW Assign Waypoints dont le nom désigne un véhicule au lieu de son groupe d'équipage (`TILW_CrewGroup.m_entityName`).
  - 6.8 (avertissement) : SlotAI dont les SlotWaypoints, Cycle compris, ne sont pas dans son propre layer.
  - 6.9 (avertissement) : Waypoint Set qui ne mène à aucun SlotWaypoint ; le SlotAI se rabat sur un Defend sur place.
  - 6.10 (erreur) : Cycle sans aucun point de passage.
  - 6.11 (info) : waypoint Animation SF donné à un SlotAI de plus d'un soldat ; seul le premier est animé.
  - Écartés : l'effet de `m_bSpawnAIOnWPPos` sur les Cycles (non démontré), la lampe des IA, le facteur de perception.
  - Tests : fixture `T_SF` sur Arland dans `Tools/MissionCheckTests`, plus les tests unitaires en français et en anglais.
- Idée mise de côté (22/11/2026) : contrôler les indicatifs des groupes jouables dans le lobby RL. Chaque groupe aurait un composant `PS_GroupCallsignAssigner` (compagnie, section, groupe), un indicatif unique dans sa faction, et un `Custom name` (`m_sCustomNameSet`) ; ces numéros donnent l'ordre des groupes dans le lobby et leur canal vocal de groupe. À faire sans rendre MM Tools dépendant de RL. Le bouton « Assign callsigns » de l'outil RL *Mission maker Tool* ne traite qu'un groupe par clic.
- Idée à discuter (21/11/2026) : un plugin « Check Last Play » (Plugins > GDC), lancé après un Play dans le Workbench. Il lirait le `console.log` du dernier Play et signalerait ce qu'aucun contrôle statique ne voit : « Failed move », prefab invalide, exceptions de script, erreurs TILW, échecs d'apparition des IA sur le navmesh, entités en double. Difficulté : le bruit du jeu et des mods ; ne garder que les lignes qui citent la mission, plus une liste de motifs connus. Préférence : un plugin à part plutôt qu'un bloc 8 de Check Mission. Piste : partir du *Dedicated Server Tool* du World Editor (`SCR_DedicatedServerPlugin`, Ctrl+Shift+D). Sondes d'abord : le tool vanilla marche-t-il Workbench ouvert, et où vont les logs ; `-adminPassword` fonctionne-t-il avec `-addons`.

## Noms des mods sans « AR »

Les TITLE des addons ont perdu « AR » (GDC Core, GDC Equipment, GDC Terrains, GDC Loadouts, GDC Mission Maker Tools) ; seul GDC AR Lib le garde, pour le distinguer de GDC_Lib d'Arma 3. Les ID et les dossiers restent inchangés. À la prochaine publication de chaque mod :

- Vérifier le champ du nom dans le dialogue de publication du Workbench (*Publish Project*) et y saisir le nouveau nom s'il affiche encore l'ancien : Core 2.3.1 et Equipment 1.1.4 s'affichent toujours « GDC AR Core » et « GDC AR Equipment » sur le Workshop (le champ semble prérempli avec le nom déjà enregistré).
- Prévenir les joueurs que l'ancien nom devient le nouveau, et mettre à jour le wiki.

Changer aussi l'ID d'un mod (par exemple « GDC AR Equipment » → « GDC Equipment ») est possible : le GUID, le Workshop, les dépendances, les listes de mods des serveurs et les références `{GUID}chemin` ne bougent pas. À faire au moment de la publication du mod, avec :

- **Passer les lanceurs aux GUID** dans `-addons` : `Tools/MissionTests/run_mission_test.ps1`, `Tools/MMLibrariesTests/run_tests.py`.
- **Préfixe `$<ID>:`** : le plugin des écrans de chargement utilise `$GDC AR Core:`, à reprendre si l'ID de GDC Core change.
- **Relancer *Update MM Libraries*** : l'index `Configs/MM Libraries/LibraryAddons.conf` enregistre l'ID de chaque mod.
- **Resynchroniser le Workbench après publication** (`Tools/ModSync`) : jusque-là, la copie téléchargée garde l'ancien ID avec le même GUID que le projet local.
- Désigner le projet par son nouvel ID dans gdc-enfusion-mcp (ou par le chemin du `.gproj`).

## Coalition VON

- **Haut-parleurs** (test du 22/11/2026 : le haut-parleur d'une radio posée au sol n'a pas semblé marcher). Cause probable : sans réglage CVON dans la config du serveur ni dans la mission, CVON crée ses réglages avec `new CVON_ServerSettings()`, sans les valeurs par défaut de ses `[Attribute]` : haut-parleurs, squelch, coupure en émission et relief désactivés. Le bloc `missionHeader.m_CVON_Settings` est maintenant dans le modèle de config serveur (`Configs/GDC MM/ServerTemplate.json` de MM Tools), donc dans toutes les configs des missions.
  - Vérifier qu'au démarrage, le log du serveur affiche « [CVON] Server settings from the server config's missionHeader ».
  - Vérifier en jeu : un joueur sans la fréquence, à moins de 8 m d'une radio posée allumée, entend l'appel par le haut-parleur.
- **Murabat, fréquence de départ des radios de véhicules** (CVON 3.2.4, [issue #42](https://github.com/CoalitionArma/Coalition-VON/issues/42)) : dans `Configs/Murabat_Frequencies.conf`, régler `m_sVehicleFrequency` à 48000, retirer le contournement (48000 en tête de `m_aSRFrequencies`) et remettre 31000 en premier. Vérifier en jeu qu'après le key fill, la radio d'un véhicule est sur 48000.

## Maintenance du modset

Sujet à reprendre dans son ensemble (11/12/2026), avec la supervision ci-dessous. Idées notées en chemin :

- **Télécharger ou mettre à jour les mods depuis le Workbench**, pour les mission makers (un plugin de GDC Mission Maker Tools qui lit l'`addons.json` de la mission, ajoute les dépendances et télécharge ce qui manque). L'API existe (`WorkshopApi.FindItem`, `WorkshopItem.AskDetail` puis `Download(callback, revision)`, dans le profil en cours), mais rien ne prouve qu'elle marche dans le Workbench hors partie : à sonder d'abord. Un mod téléchargé ne sert qu'après redémarrage. Repli : le serveur dédié sait télécharger dans un dossier choisi (`-addonDownloadDir`). Aujourd'hui : rejoindre le serveur GDC dans le jeu, puis `Tools/ModSync`.
- **Dépendance au Reforger Lobby** : RL est très actif (10 versions entre le 07/11 et le 09/12), mais ses changements nous cassent parfois des choses (interface forcée en russe, corrigée par GDC RL Fixes 1.0.2). Aujourd'hui : versions de RL et PSCore fixées dans les missions, correctifs dans GDC RL Fixes, signalements sur GitHub. Un fork n'est pas possible sans accord des auteurs : RL est en APL-ND, PSCore en licence propre, les dépôts n'ont pas de licence (environ 42 000 lignes de scripts au total).

## Supervision des mods sur le serveur GDC

Fait : la supervision tourne sur le PC, avec le skill `gdc-mod-supervision` de Claude Code et `Tools/ModSync` (anciennes versions gardées, comparaison, conflits, ordre des listes, test de compilation, page pour les admins). Elle sait déjà faire télécharger par le serveur dédié Windows une version précise d'un mod (champ `version` de la config, `-addonDownloadDir`).

Reste le but de cette section : que la supervision ne dépende plus du PC de l'admin qui a Claude Code. Le serveur GDC (Linux, notre serveur de jeu) ferait le travail mécanique, et l'analyse finale se ferait avec Claude Code ou, sans abonnement, en déposant les résultats dans claude.ai.

- Fait (06/12/2026) : le préalable, publier enfusion-mcp-py pour les autres admins GDC. Il est devenu gdc-enfusion-mcp, public sur GitHub (GdC-Framework/gdc-enfusion-mcp) ; la supervision s'en sert pour son lecteur de `.pak`.
- Faire tourner la supervision avec une instance à part du serveur dédié (profil, port et dossier de mods distincts), sans toucher au serveur de jeu ni à ses mods.
- Suivre les mises à jour des mods du modset et garder l'ancienne version avant chaque mise à jour, comme `before` le fait sur le PC.
- Porter sous Linux ce qui en dépend : `mod_supervision.py` (chemins `My Games`) et les outils de gdc-enfusion-mcp qu'elle utilise (`addon_snapshot`, `addon_diff`, `addon_exposure`, `mod_conflicts` : chemins des profils Windows), et le test de compilation (`run_mission_test.ps1 -Compile`, aujourd'hui en PowerShell avec l'exécutable Windows).
- Ne publier que des résultats compacts : `report.json`, `conflicts.json`, comparaisons des fichiers qui touchent GDC. Les mods eux-mêmes ne quittent pas le serveur.
- Écrire un skill claude.ai « analyse de supervision » qui prend ces fichiers en entrée, pour un admin sans Claude Code.
- À vérifier avant de copier des fichiers de mods ailleurs que sur le serveur : les conditions du Workshop et les licences des mods.

## Signalements aux auteurs de mods

- Signaler à Bacon que l'addon ZU-23 ne déclare `BaconZU23_Turret_Deployed` et `Ural4320_ZU23` dans aucun catalogue de faction, seulement dans un ancien registre Game Master.
- Signaler à l'auteur de CVON que, sans réglages dans la config du serveur ni dans la mission, un serveur perd haut-parleurs, squelch, coupure en émission et relief (voir « Coalition VON »).
- **Demandes de fonctionnalités à BI** (les deux premières viennent de *Purée de poix*, qui a dû écrire des scripts pour ce que le jeu devrait fournir) :
  - **Détecter un tir d'IA sur le serveur** (l'équivalent de l'event handler « Fired » d'Arma 3). `OnProjectileShot` ne concerne que les joueurs ; `SCR_MuzzleEffectComponent.OnFired` ne part que sur les machines qui affichent le tir (pas sur dédié) ; OpsTrack fait relayer les tirs par les clients. Demander un événement serveur pour tout tir (joueur ou IA, à pied ou en tourelle). En attendant, `GDC_FirstShotFlagEntity` (GDC Missions) suit les munitions toutes les 0,5 s.
  - **Compter les joueurs vivants d'une faction, sur un événement** (mort d'un joueur), pour des conditions du type « la moitié du groupe est tombée ». Ni le jeu, ni le Scenario Framework, ni TILW ne le proposent. En attendant, `GDC_PlayersLostFlagEntity` (GDC Missions) compte toutes les 5 s.
  - **Ombrer le relief sur la carte 2D de tous les terrains** (l'équivalent de `drawShaded` dans `RscMapControl` d'Arma 3, que notre mod STDR_map_shadow réglait à 0,4). Dans Reforger, l'ombrage n'existe que s'il est dessiné dans l'image de fond du terrain (`Satellite background image` du `MapEntity`) : un mod doit donc remplacer l'image de chaque terrain, avec la question des licences pour les terrains moddés. Demander un ombrage calculé par le moteur à partir des altitudes, avec une intensité réglable dans la config de la carte (`MapPropsDefault.conf`).

## Missions

### Davay, duy na Gruwice

- Régler la durée du noir sur Zimnitrita, pour le trajet d'environ 7 km depuis la base.
- Vérifier que les IA utilisent les passerelles et échelles ajoutées, probablement absentes du navmesh de Zimnitrita.

Suite des tests automatiques (`Tools/MissionTests`) : dernier passage le 05/12 sous RL, 115 réussis et 6 échecs. Avec des minuteries réduites (`-TimeScale 0.05`), les trajets des QRF ne sont pas vérifiés jusqu'au bout : relancer en temps réel avant de conclure sur les points 2 et 3.

- **M2HB de PR3 presque jamais servie** : `PR3_grp` (point `PR3_WP_GetIn`, GetInNearest) ne monte pas dans `PR3_Emplacement`. Ce n'est ni la faction `US` de la composition ni le LOD des IA. Ajouter au test un diagnostic de PR3 (positions des 2 hommes, distance à la M2HB, point de passage courant, LOD des agents), puis corriger.
- **Groupe « Bloc » vers `Wp_Def1` perdu** (15/11) : parti de Spawn_1 (port), il finit en 9810 / 4719 au bord de l'eau, à 920 m de son point. Changer son point d'apparition ou lui donner un point intermédiaire.
- **QRF arrêtés** : en 10136 / 5365 (3 groupes, 15/11) et en 10166 / 4992 (30/11). Peut-être un combat contre le PL invulnérable à l'hôtel (biais du test) : ajouter l'état de combat des groupes au test pour trancher.
- **Patrouilles immobiles** (30/11) : `Pat_Center_grp` ou `Pied_SO_grp` selon le lancement. À surveiller.
- **IA au départ** : 76 au lieu de 78 une fois sur trois le 30/11. À surveiller.
- Relancer le test après corrections, puis commiter la mission.
- À la main (passe 3, avec des joueurs) : audio des radios, visuel (briefing, marqueurs, interface d'appui feu, fondu), passage au sous-sol de l'hôtel, difficulté, outils GM, version publiée sur un vrai serveur.

### Purée de poix

- **Vague 4 du réveil de la base** (escouade complète du bâtiment 3, 5 min après le premier tir), demandée le 29/11/2026 : deux escouades, la seconde arrivant 10 minutes après la première.

### Easy Csorgy

`{1DC01AAACFFA8B63}Prefabs/Vehicles/Tracked/BMP1/BMP1_base.et` vient d'un mod externe, absent de la liste de la mission et des mods téléchargés sur ce PC : trois BMP posés (`AI/AI_RUS.layer`) et un `TILW_SpawnVehicleInstruction` (`default.layer`). Charger le mod dans le Workbench, puis relancer Server Config.

### Marsoc 01

Très vieille mission : `{CF0C0D7835A39A79}Character_RHS_USMC_MARSOC_Rifleman_LAT_SF.et` (`players.layer`) n'existe plus dans GDC Missions.

### Maintenance après le retrait de GameMasterFX et de RHIB

En 1.9, GameMasterFX 1.7.0 et RHIB 1.0.20 cassent la compilation des scripts. Ils ont été retirés des dépendances de GDC Core et de GDC Equipment (novembre 2026). Les missions qui les utilisent ne s'ouvrent plus correctement sans eux : les charger à part dans le Workbench pour les reprendre. Attention : enregistrer un monde sans ces mods chargés supprime leurs prefabs des layers.

- **Entre Deux** : les RHIB `RHIB_LZ_*` (`framework.layer`) portent l'interaction « Fin de mission ». Les remplacer par un autre objet et corriger le briefing (« sur l'avant du RHIB », `briefing.layer`).
- **Gulf Coast Mission 06 et 06b** : 10 feux et 6 fumées de GameMasterFX (`build.layer`). Le terrain reste de toute façon bloqué par le navmesh de Gulfcoast.
- **Return To Babaorum** : 2 feux et 1 fumée de GameMasterFX (`items.layer`).
- Pour chaque mission, choisir entre retirer les éléments, les remplacer par des éléments du jeu de base, ou ajouter le mod à la config serveur de la mission une fois corrigé par son auteur.
