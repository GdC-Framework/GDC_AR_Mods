# Backlog

Travaux à faire sur les mods et les outils communs, sans ordre de priorité imposé. Un point terminé est retiré d'ici ; s'il est publié, il passe dans le [changelog](CHANGELOG.md).

Dans leur propre dépôt : [GDC Core](https://github.com/GdC-Framework/GDC_Core/blob/main/BACKLOG.md), [GDC AR Lib](https://github.com/GdC-Framework/GDC_AR_Lib/blob/main/BACKLOG.md) et [GDC Mission Maker Tools](https://github.com/GdC-Framework/GDC_MM_Tools/blob/main/BACKLOG.md).

## Découpage du dépôt

Terminé le 27/12/2026. **Règle : un mod publié sur le Workshop = un dépôt**, avec son changelog et son backlog.

- Dans GdC-Framework, relecture demandée sur `main` (les administrateurs peuvent passer outre) : [GDC_Core](https://github.com/GdC-Framework/GDC_Core), [GDC_Equipment](https://github.com/GdC-Framework/GDC_Equipment), [GDC_RL_Fixes](https://github.com/GdC-Framework/GDC_RL_Fixes), [GDC_RL_CVON](https://github.com/GdC-Framework/GDC_RL_CVON), [GDC_AR_Lib](https://github.com/GdC-Framework/GDC_AR_Lib), [GDC_MM_Tools](https://github.com/GdC-Framework/GDC_MM_Tools).
- Chez tanin69, en privé : GDC Missions (renommé « GDC Missions tanin »), avec les configs serveur de ses missions et `MissionTests`, et les anciens addons de missions.
- Ici : les outils communs, la liste générale des mods du serveur et les addons non publiés (GDC Terrains, GDC Loadouts, GDC Compositions). Un addon prend son dépôt le jour où il est publié.

Les outils d'ici cherchent les autres dépôts **clonés dans le même dossier parent**. Pour un nouveau dépôt, l'ajouter à `Workbench_GDC.bat`, `mod_supervision.py` et `publish_mod.py`. Derniers commits avant chaque étape : tags `avant-decoupage`, `avant-decoupage-2` et `avant-decoupage-3`. À l'ancien emplacement des mods, il reste un renvoi par page de documentation : la version publiée de MM Tools et le wiki pointent dessus.

- Publier MM Tools avec la nouvelle adresse des fiches, puis corriger les liens du wiki.
- `run_mission_test.ps1 -Compile`, que demande la supervision, est dans le dépôt privé des missions : décider s'il doit revenir ici pour que d'autres admins puissent superviser.

## Noms des mods sans « AR »

Les TITLE des addons ont perdu « AR » (GDC Core, GDC Equipment, GDC Terrains, GDC Loadouts, GDC Mission Maker Tools) ; seul GDC AR Lib le garde, pour le distinguer de GDC_Lib d'Arma 3. Les ID et les dossiers restent inchangés. À la prochaine publication de chaque mod :

- Vérifier le champ du nom dans le dialogue de publication du Workbench (*Publish Project*) et y saisir le nouveau nom s'il affiche encore l'ancien : Core 2.3.1 et Equipment 1.1.4 s'affichent toujours « GDC AR Core » et « GDC AR Equipment » sur le Workshop (le champ semble prérempli avec le nom déjà enregistré).
- Prévenir les joueurs que l'ancien nom devient le nouveau, et mettre à jour le wiki.

Changer aussi l'ID d'un mod (par exemple « GDC AR Equipment » → « GDC Equipment ») est possible : le GUID, le Workshop, les dépendances, les listes de mods des serveurs et les références `{GUID}chemin` ne bougent pas. À faire au moment de la publication du mod, avec :

- **Passer les lanceurs aux GUID** dans `-addons` : `run_mission_test.ps1` (dépôt des missions), `Tools/MMLibrariesTests/run_tests.py` (GDC_MM_Tools).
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
