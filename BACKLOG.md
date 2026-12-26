# Backlog

Travaux à faire sur les mods et les missions, sans ordre de priorité imposé. Un point terminé est retiré d'ici ; s'il est publié, il passe dans le [changelog](CHANGELOG.md).

Dans leur propre dépôt : [GDC AR Lib](https://github.com/GdC-Framework/GDC_AR_Lib/blob/main/BACKLOG.md) et [GDC Mission Maker Tools](https://github.com/GdC-Framework/GDC_MM_Tools/blob/main/BACKLOG.md).

## GDC Core

- Réintégrer **Fixed Load Casualty Vehicles** : surcharge de `Vehicle_base.et` (tout véhicule peut recevoir un blessé) et script à réécrire. Le sien charge le blessé dans une place patient puis aussi dans une place passager, en validant l'action deux fois.
- Non testé automatiquement : la grenade dégoupillée qui tombe quand un joueur perd connaissance.
- Retirer les 14 écrans de chargement de mission restants (`UI/MissionLoadingScreens/`, png + edds + meta) après avoir prévenu les MM. Depuis le 19/12/2026, les missions de tanin69 pointent vers des copies dans GDC Missions (nouveaux GUID) ; les écrans restent dans Core pour les missions construites hors du dépôt, qui perdront leur écran au retrait. Les 5 écrans que n'utilisait aucune mission du dépôt ont déjà été supprimés.

## Découpage du dépôt

Décidé le 18/12/2026 : publier un mod ne doit pas entraîner le travail non publié d'un autre, et les relectures se font par mod. Étude d'impact faite le 26/12/2026. **Règle retenue : un mod publié sur le Workshop = un dépôt.** Les 16 PR d'avant le découpage sont fusionnées.

### Répartition

| Addons | Destination |
|---|---|
| Publiés et suivis : GDC Core, GDC Equipment, GDC AR Lib, GDC Mission Maker Tools, GDC RL Fixes, GDC RL-CVON, GDC Missions | un dépôt chacun, avec ses tests, son changelog et son backlog |
| Publiés, anciens (2025) : Zimnitrita MCM Custom, Zimnitrita Modern Combat Missions | à archiver, sauf s'ils servent encore |
| Sans page publique : GDC Terrains, GDC Loadouts, GDC Compositions, GDC Missions Everon, GDC COE2 | restent ici ; un dépôt le jour où ils sont publiés |

`GDC_AR_Mods` devient le dépôt commun : outils (`Workbench`, `ModSync`, `Publish`, `ServerLogReport`), skills, backlog général. `MissionTests`, `RLMigration` et `_ServerConfigs` suivent GDC Missions.

**Ordre** : MM Tools et Lib, les seuls addons touchés par les 16 PR ; puis Core, Equipment, RL Fixes et RL-CVON ; Missions en dernier, quand ses modifications en cours sont triées.

### État

**Fait le 27/12/2026 : [GDC_MM_Tools](https://github.com/GdC-Framework/GDC_MM_Tools) et [GDC_AR_Lib](https://github.com/GdC-Framework/GDC_AR_Lib)**, avec leur historique, relecture demandée sur `main` (les administrateurs peuvent passer outre). Dernier commit avec tous les mods : tag `avant-decoupage`. À leur ancien emplacement, il ne reste qu'un renvoi par page de documentation : la version publiée de MM Tools et le wiki pointent dessus.

Les outils d'ici cherchent ces dépôts **clonés à côté de celui-ci**, dans le même dossier parent : `Workbench_GDC.bat`, `run_mission_test.ps1`, `mod_supervision.py`, `publish_mod.py`.

- Publier MM Tools avec la nouvelle adresse des fiches, puis corriger les liens du wiki.
- Prévenir les MM qui travaillent depuis le dépôt.

### Ce qui ne change pas

GUID, dépendances entre addons, références `{GUID}chemin`, pages du Workshop et listes de mods des serveurs : rien n'y dépend du dépôt.

### Pour les mods suivants

1. Trier ou commiter les modifications locales du mod (GDC Missions surtout). Sauvegarde complète : `git clone --mirror`, plus `.git/lfs`.
2. Extraire le mod avec son historique (`git filter-repo`) dans une copie : l'historique d'ici n'est pas réécrit. Y ajouter licences, `.gitignore`, `.gitattributes` (règles Git LFS pour Core et Missions), changelog et backlog du mod.
3. Contrôler en local : fichiers identiques, tests, empaquetage par `Publish` sans envoi.
4. Créer le dépôt, pousser, retirer le mod d'ici, ajouter le dépôt aux quatre outils ci-dessus et à `run_tests.py` de `MissionCheckTests` (GDC RL Fixes, GDC Missions).

Pour GDC Missions : `_ServerConfigs` reste à côté du dossier de l'addon (le plugin Server Config y écrit) ; `migrate_missions.py` et `mod_supervision.py` lisent les missions et leurs configs.

### À décider

- Relecture obligatoire ou non sur `main` pour les mods suivants.
- Sort des anciens addons de missions (Zimnitrita MCM Custom et Modern Combat Missions, 60 Mo) : les garder ou les archiver.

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

## Gestion des configurations du serveur

Idée discutée le 26/12/2026, rien de commencé. But : rendre sûr et fluide le passage d'une mission du MM aux admins (5 admins, dont 3 ou 4 actifs sur Arma Reforger), sur un serveur géré par Pterodactyl.

**Principe : le MM ne fournit que ce qui est propre à sa mission**, c'est-à-dire le `scenarioId` et la liste de ses mods. Le reste vient d'un seul fichier commun tenu par les admins : mods communs, réglages du serveur, ACE et CVON. Vérifié sur les 23 configs de `_ServerConfigs/tanin69` : tous les réglages sont identiques ; seuls changent le scénario et 0 à 4 mods, placés avant les 7 mods communs, toujours dans le même ordre.

- **Assemblage** : fichier commun + fichier de la mission + mots de passe, de préférence au démarrage du serveur, sinon dans le script d'envoi. Prévoir des exceptions facultatives par mission (nombre de joueurs, par exemple), signalées à l'admin. Premier essai : redonner exactement les configs actuelles.
- **Contrôle automatique** : scénario présent dans un des mods de la liste, mods publics sur le Workshop, ni doublon ni `version`, aucun mot de passe, aucun `<…>` restant dans la config assemblée. Il ne remplace pas le test en jeu.
- **Dépôt par le MM** : formulaire GitHub (*issue form*) dans un dépôt privé de GdC-Framework, distinct de celui-ci. MM en lecture, admins en écriture ; un admin valide par une étiquette, puis le fichier de la mission est enregistré et envoyé au serveur. Il faut un compte GitHub par MM ; sinon un admin remplit le formulaire, ou un bot Discord utilise le même contrôle.
- **Choix de la mission dans Pterodactyl** : variable `MISSION` en liste déroulante, par une règle `required|in:A,B,C` (vu dans le code du panel 1.11.11 ; absent en 1.4.0). N'y mettre que les missions jouables du moment. L'API ne permet pas de modifier l'egg : la ligne se colle à la main dans le panel. Si le fichier de la mission manque, refuser de démarrer.
- **Mots de passe** : dans les variables du panel, masquées aux comptes limités, jamais dans un dépôt ni dans la console.
- **Changer de mission par un redémarrage**, pas en jeu : ACE et CVON ne lisent leurs réglages qu'au premier chargement, et chaque mission a ses mods. Server Admin Tools 1.7.1 ne gère pas les missions ; Scenario Reload Menu ajoute cette fonction, mais sa fiche l'annonce en panne en multijoueur depuis la 1.6.
- **À réunir avant de commencer** : export de l'egg actuel (sans mot de passe), version du panel, place pour un serveur d'essai, nombre de MM et comptes GitHub.
- **Ordre proposé** : fichier commun, assemblage et contrôle (`Tools/ServerConfig`) ; puis dépôt et formulaire ; puis egg et envoi au serveur.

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

### Reprise et migration des anciennes missions vers RL

Toutes les missions du dépôt sont concernées, sauf *Le maquis de Tyrone*.

- Missions sans header, `scenarioId` resté `<SCENARIO_ID>` : Davay, Ca Flume, Gulf Coast 06b. Créer le header puis relancer Server Config.

### Soldats de GDC Missions

- `Character_USSR_Medic.et` remplace le soldat du jeu sous le même chemin : il s'applique en delta sur celui du jeu de base. Il change le gilet (Lifchik au lieu du harnais médical) sans retoucher deux lots qui visent encore le harnais : la gourde `{7A13C0A0F1A85006}` du jeu de base, et la lampe `{5D7CC173E6675BF5}` que FIA US USSR Winter Uniforms y déplace quand ce mod est chargé. En jeu, ces deux objets n'ont pas de rangement porté (le Loadout Editor les signale « not on the current gear », règle 3.10). Surcharger leur destination, de préférence avec le Loadout Editor, et regarder les autres rôles USSR qui changent de gilet. Dans le même prefab, remplacer le `Enabled 0` de la pochette médicale `{5D2678DF51A4FB4E}` (lot du jeu de base, coupé à la main en 2025) par un lot vidé (`PrefabsToSpawn {}`) : le Loadout Editor n'aura plus de lot coupé à signaler, pour ce soldat comme pour ses enfants (WIC Medic de *Le maquis de Tyrone*). Constaté le 20/12/2026.

### Projet : libération d'otages (en attente)

Décidé le 21/12/2026. Joueurs US modernes en trois groupes : otages, commando, hélico. Les otages sont des joueurs. Les Igla sont tirés par l'IA.

**Mis en attente le 21/12/2026, faute de terrain.** Il faut une carte du Moyen-Orient ou d'Afrique avec une assez grande ville. Seule Mogadishu est utilisable, mais à éviter pour le moment. Kharzabad : villes sans intérêt. Al-Shabur Province 1.0.6 : plante au chargement de son mode GM (monde construit avec des prefabs de Takistan et d'Inyanga non déclarés en dépendances, `dum_istan4.et` absent d'ArmaTerrainCore). Pistes non essayées : Benghazi, Ridgefire Province, Sirte, Ardestan.

- **Briefing séparé par groupe : trois factions alliées.** Le briefing du lobby RL ne se découpe que par faction (`m_aVisibleForFactions` de `PS_MissionDescription`), pas par groupe. Créer deux factions de plus, avec le même équipement US moderne et des prefabs de personnages enfants, amies entre elles et ennemies de l'IA. À vérifier sur serveur dédié : repères 3D de CSI (sans doute limités à la faction), radios CVON, tickets TILW (faction déclarée), verrouillage éventuel de l'hélico par faction.
- **Neutraliser une sentinelle sans arme à feu** : le jeu de base n'a pas de couteau, seulement la baïonnette sur un fusil (dégâts du coup ×5). Soit un fusil avec baïonnette sans chargeur, soit un mod de couteau (Functional Knives, licence APL ; Knifes ; More Bayonets), à passer par la supervision des mods avant ajout. Tester l'effet d'un coup avec la médecine ACE.
- **Igla tirés par l'IA** : Igla et Stinger existent dans WCS_Armaments (guidage infrarouge, pas de tir sans accrochage), mais l'IA du jeu de base ne sait pas accrocher sa cible. Il faut un mod (AI Using Stingers, LockingAndFlaresForAIHelis), à tester ; sinon le ZU-23 (déjà dans le modset).
- **Balise de l'otage** : `GPSRadioBeacon.et` de RHS Status Quo, posée au sol puis allumée ; fréquence 105 à 220, portée 4 km, émission 15 min. Elle se trouve avec le détecteur de spectre RHS (`Device_SpectrumDevice_*`, emplacement d'arme principale), pas sur la carte. Le gestionnaire RHS est dans `GameMode_Base.et`, dont hérite le mode de jeu RL. À vérifier : un otage menotté par ACE peut-il poser et allumer la balise, peut-on la rallumer, les autres signaux affichés par le détecteur.
- Monde de test sur Arland pour ces quatre points, avant de commencer la mission.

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
