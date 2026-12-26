# Tests automatisés des missions

Joue une mission sans intervention sur un serveur dédié local (exécutable Diag) avec 2 clients, à partir des sources du dépôt et de celles des dépôts des mods GDC, clonés à côté, puis donne un bilan `PASS` / `FAIL` / `WARN` et les erreurs des 3 logs, regroupées.

## Lancer

Le Workbench doit être fermé.

```powershell
powershell -ExecutionPolicy Bypass -File Tools/MissionTests/run_mission_test.ps1 -Mission Davay
```

- Deux fenêtres de jeu s'ouvrent : n'y touche pas, le serveur pilote tout.
- `-Compile` : compile les scripts du jeu de tout le modset et s'arrête **avant le chargement du monde**, en 3 s. Résultat « COMPILED » ou « COMPILATION FAILED » avec les erreurs (fichier et ligne). Le serveur ne compile pas le module `WorkbenchGame` (plugins Workbench) : pour lui, il faut le Workbench.
- `-Smoke` : serveur seul sur un monde **Arland** (`_Tests/GDC_Teleport_Arland.ent`), le terrain le plus rapide à charger : compilation, chargement du monde et démarrage d'une partie, sans scénario (environ 30 s). Attrape en plus les prefabs ou configs illisibles et les erreurs à l'initialisation du mode de jeu. Résultat « COMPILED AND STARTED » ou la cause de l'échec.
- `-NoClients` : serveur seul sur le monde de la mission, pour vérifier que son scénario démarre. Il s'arrête alors sur « Two players connected ».
- `-TimeoutMinutes` : 60 par défaut.
- `-TimeScale` : réduit les minuteries de la mission, par exemple `-TimeScale 0.05` pour qu'un délai de 1200 s passe à 60 s. Sont concernés :
  - les délais des instructions TILW et la durée de capture des déclencheurs TILW ;
  - les actions différées, comptes à rebours et apparitions répétées de Scenario Framework ;
  - les fondus de brouillard GDC.

  Le serveur les réduit dès le lobby, et les scénarios comparent leurs mesures aux délais réduits. La marche des IA, elle, garde son rythme réel : un groupe encore en route à la fin, ou un hélicoptère retiré avant son orbite, est signalé à titre d'information, pas en échec. Un groupe bloqué reste un échec. Davay passe ainsi d'environ 40 à 8 minutes.
- `-Lobby RL` (par défaut) ou `-Lobby Community` : charge le Reforger Lobby d'origine, ou Reforger Lobby Community avec le pont *GDC RL-CVON*. L'addon de test ne dépend d'aucun lobby : le même code tourne avec les deux.
- `-ExtraAddonsDir` et `-ExtraAddons` : chargent des mods en plus du modset (dossiers et ID ou GUID, séparés par des virgules), par exemple un mod candidat et ses dépendances, avec `-Compile`. Ces dossiers passent en premier : un mod qui s'y trouve remplace la copie de même GUID téléchargée du Workshop. C'est ainsi qu'on teste une version modifiée d'un mod du modset, depuis ses sources (y mettre son `resourceDatabase.rdb`).

Les logs sont dans `Documents/My Games/GDCAutoServer`, `GDCAutoClient1` et `GDCAutoClient2`.

## Fonctionnement

- L'addon `GDC_MissionTests` (ID `GDC Mission Tests`) n'est chargé que par ce script. **Il n'est jamais publié** et ne modifie ni les missions ni GDC AR Lib.
- Le serveur est lancé avec `-gdcTest <Mission>`. Le mode de jeu crée alors l'entité `GDC_MissionTestRunnerEntity`, qui déroule le scénario de la mission et mesure les FPS du serveur.
- Le serveur fait tout lui-même :
  - il attribue les slots du lobby aux deux clients et fait avancer le lobby jusqu'à la partie ;
  - il rend les joueurs de test invulnérables ;
  - il les déplace avec la séquence de téléportation de GDC AR Lib ;
  - il appelle directement les modules (téléportation, appui feu) au nom des joueurs.

## Pièges de lancement

Le script règle déjà tout cela. C'est à savoir pour écrire un autre lanceur.

- **Clients : `-noBackend -userName <profil>`.** Sans `-noBackend`, les deux clients prennent l'identité Steam de l'utilisateur. Depuis la version 1.9.0.42 du 26/11/2026, il faut aussi un nom différent par client : sinon les deux arrivent avec le même nom et une identité nulle, et le serveur refuse le second (« Another connected player with the same identity found », expulsion `DUPLICATE_PLAYER_IDENTITY`).
- **Serveur : `-scrDefine ENABLE_DIAG -scrDefine GAME_MODE_DEBUG -rpl-validation-scr-disable`.** Le client Diag définit `ENABLE_DIAG` et `GAME_MODE_DEBUG`, le serveur Diag seulement `DEBUG`. Sans ces options, la somme de contrôle des scripts diffère et les clients sont expulsés. Avec elles, l'erreur de somme de contrôle s'affiche encore dans le log, mais elle est sans effet.
- Un client met environ 2 min à charger Zimnitrita.
- Les erreurs « Dedicated server is not correctly configured to connect to the BI backend » sont du bruit propre à cet environnement de test.

## Ajouter une mission

1. Écrire `Scripts/Game/GDC/MissionTests/Missions/GDC_MissionTest_<Mission>.c`, une classe dérivée de `GDC_MissionTest` qui implémente `RunStep()`. Les outils communs sont dans `GDC_MissionTest.c` : recensement des IA, inventaires, slots du lobby, drapeaux TILW, radios CVON…
2. Ajouter une ligne dans `GDC_CreateMissionTest()` (`GDC_SCR_BaseGameMode_MissionTest.c`).
3. Ajouter le monde dans `$worlds` de `run_mission_test.ps1`. Si la mission utilise d'autres mods, compléter `$addons`.

## Voice : Coalition VON en partie (~5 min)

Sur le monde Arland, avec l'un ou l'autre lobby (`-Lobby`). TeamSpeak n'est pas nécessaire : chaque client lit les gains que CVON écrit pour le plugin (`$profile:/VONData.json`).

- **Inscription :** chaque joueur est inscrit une seule fois dans CVON (GDC Core, et le pont sous Community).
- **Partie :** les deux soldats vivants et proches, chacun entend l'autre (gains non nuls).
- **Mort du joueur 2 :** le joueur 1 ne l'entend plus. Le joueur 1 est ensuite envoyé à 2,2 km, et la caméra du mort est placée près de lui : le client du mort reçoit le joueur 1 et CVON écoute depuis la caméra.
- **Ce qu'entend le mort :** le joueur 1, près de sa caméra (gains non nuls). CVON coupe tous les gains d'un auditeur mort ; GDC Core 2.8.0 laisse passer la voix directe tant que la caméra a quitté le corps (hook `CanHearWhileDead` de CVON 3.2.6).

Non couvert : le son réel, les radios, la voix du lobby et du briefing.

## RLNew : nouveautés de Reforger Lobby 1.6.127 (~5 min)

Sur le monde Arland, avec Reforger Lobby seulement. Couvre les fonctions ajoutées entre la 1.6.121 et la 1.6.127, toutes actives par défaut.

- **Libération de slot :** le chef de groupe libère le slot d'un membre, au choix des slots et au briefing. Refusé à un simple membre, et refusé une fois en jeu.
- **Page Uniformes :** présente au briefing sur les deux clients, avec du contenu ; le test l'ouvre.
- **Gel strict :** le prefab du lobby met 10 s. Le test le ramène à 0, comme les missions GDC, et vérifie que les joueurs ne sont pas gelés.
- **Première personne :** le joueur 2, mort, regarde le joueur 1 à 2,2 km de son corps : vue à hauteur de ses yeux, voix entendue (gains CVON), puis retour à la caméra libre.

Non couvert : les clics dans les menus (le test appelle les mêmes fonctions), le son réel, le verrou de camp des spectateurs, la vue dans un véhicule ou dans une lunette.

## Support : module d'appui feu de GDC AR Lib (~5 min)

Sur son monde de test (`_Tests/GDC_Support_AutoTest.ent`, Arland), avec l'un ou l'autre lobby (`-Lobby`). Le serveur donne les slots et lance la partie. Les vérifications sont celles de GDC AR Lib : son entité `GDC_SupportTestEntity` les fait sur le client du joueur 1, dès qu'il contrôle un soldat. Le bilan les affiche sous `support:`, dans les lignes du premier client.

- grille, limites des réglages, accès (grade, objet), zones autorisées ou interdites, portée et temps de vol ;
- marqueurs de carte : reçus par le client de la bonne faction, absents pour l'autre faction ;
- missions : refus du serveur, consommation, mission en cours, délai entre deux missions.

Le serveur attend que le test ait consommé la dernière mission du module `T_Sequence`.

## Teleport : modules de téléportation de GDC AR Lib (~4 min)

Sur leur monde de test (`_Tests/GDC_Teleport_AutoTest.ent`, Arland), avec l'un ou l'autre lobby (`-Lobby`). Le serveur donne les slots et lance la partie. Les vérifications sont celles de l'entité `GDC_TeleportTestEntity` de GDC AR Lib, affichées sous `teleport:` :

- premier joueur : refus du serveur (grade trop bas, module trop loin), téléportation de groupe puis individuelle, saut d'horloge ;
- second joueur : emmené par la téléportation de groupe, laissé sur place par l'individuelle ;
- tous : ligne au sol pour le seul module qui la demande, et jamais sur le serveur.

Le serveur attend l'arrivée du premier joueur à `Dest_Ind`, puis 30 s pour le second.

## Tilw : ce que TILW attend du début de la partie (~2 min)

Sur son monde de test (`_Tests/GDC_Tilw_AutoTest.ent`, Arland), avec l'un ou l'autre lobby (`-Lobby`). Il vérifie les fonctions de TILW qui suivent le passage du lobby à la partie (`TILW_Lobby.GetOnGameStateChange()`) :

- avant la partie : l'équipage pregame est dans son véhicule ; l'autre équipage, l'objet du générateur sans pregame et l'événement de début de partie attendent. Le serveur avance ensuite l'horloge de 3 h, comme un long briefing ;
- au début de la partie : les deux équipages sont à bord, l'objet est apparu, l'événement a eu lieu, et l'horloge est revenue à l'heure de départ.

Puis le code lobby propre à TILW : tickets écrits et relus, mort du second joueur sans ticket (spectateur), puis l'événement TILW `T_Respawn` lui donne un ticket et le fait réapparaître.

Comme le vrai modset, le lanceur ne liste pas TILW : GDC AR Lib l'amène après le lobby (et après GDC RL Fixes, qui définit `PS_LOBBY` sous le RL d'origine). Si TILW passe avant le lobby (ou avant GDC RL Fixes), son code lobby n'est pas compilé et tout le scénario échoue. GDC AR Lib ne corrige plus rien de TILW depuis le 09/12/2026 : sous RL, 21/21 avec GDC RL Fixes seul. Pour tester une autre copie de TILW, la charger avec `-ExtraAddonsDir`.

## CSI : couleurs d'équipe de COALITION Squad Interface (~15 min)

Recherche du défaut de la partie du 22/11/2026 : cliquer sur une couleur ne fait rien (voir `BACKLOG.md`). Sur le monde Arland, le serveur ordonne à un client de demander une couleur, puis vérifie la couleur dans ses données CSI et fait vérifier les deux clients. Chaque demande prend une autre couleur : une vérification ne peut pas réussir sur une valeur ancienne.

1. **Partie, appel direct :** le chef demande la couleur de l'autre joueur par l'appel réseau de CSI, sans menu.
2. **Lobby :** le même appel pendant le choix des slots, puis pendant le briefing.
3. **Partie, menu de groupe :** le chef ouvre le menu de groupe, choisit la tuile de son groupe, puis celle de l'autre joueur, et clique sur le bouton de couleur.
4. **Partie, menu du joueur :** l'autre joueur choisit sa propre couleur dans le menu CSI des joueurs qui ne sont pas chefs.
5. **Retour d'un joueur :** l'autre joueur quitte le serveur, puis son client est relancé. Il doit voir la couleur donnée au chef pendant son absence. Une nouvelle demande du chef pour lui, puis la sienne, doivent ensuite aboutir.

Le log de chaque machine trace où passe une demande (lignes `CSI trace`) : reçue par le serveur, ignorée ou diffusée, puis appliquée sur chaque machine. Les vérifications du serveur relèvent aussi ce dont une demande dépend : gestionnaires de CSI, lien de chaque joueur vers le gestionnaire de diffusion, données de chaque joueur.

- **Relance d'un client :** quand le serveur écrit `[GDC_MissionTest] RELAUNCH <profil>`, le lanceur arrête ce client et le relance. Le scénario s'en sert au cas 5.
- **Non couvert :** le vrai clic à la souris. Les boutons sont déclenchés par script, sans passer par la souris.

## WIC : Le maquis de Tyrone (~13 min)

Sur Winter Everon, avec les mods d'hiver de la mission. Les deux joueurs, invulnérables, attendent dans un bois à l'ouest du camp, à moins de 1 km des FIA surveillés (au-delà, les IA sont mises en sommeil).

- **Mise en place :** entités nommées, 114 FIA, effectif de chaque groupe contrôlé.
- **Repos :** les patrouilles Pat_W et Pat_E passent par leurs trois points ; la réserve reste groupée et en place ; les postes, Grp_H et les groupes de Base2 tiennent leur position.
- **Contact :** le joueur 1 est envoyé devant le poste ouest et lui tire dessus en deux rafales. Pat_W et la réserve doivent venir, Pat_W sans être attirée vers Tyrone. Le bilan donne aussi les tirs du poste et ce que la réserve sait de la menace.

Les joueurs tirent par un ordre de test (`GDC_TestFire` dans `GDC_SCR_PlayerController_MissionTest.c`) : la machine du joueur appuie sur la détente toutes les 0,6 s, recharge, et renvoie au serveur le nombre de balles tirées. Sans tir, un groupe sans point de passage comme la réserve n'a rien à entendre et ne bouge pas.

## PDP : Purée de poix (~40 min)

Le client 1 prend le Pilot (aSokol), le client 2 le TL de Voron. Les délais de la mission sont les vrais, sauf la levée du brouillard (7h00, soit 48 min après le début de la partie, sur 15 min) : le test vérifie ces délais dans le lobby, puis les ramène à 60 s et 120 s. Le lanceur charge en plus `REAPER_AiHelicopters`. Les joueurs sont déplacés par un RPC de test (`GDC_SCR_PlayerController_MissionTest.c`), faute de module de téléportation dans la mission.

Contrôles et parties non couvertes : `PLAN_DE_TEST.md` de la mission.

## Davay, duy na Gruwice (~40 min)

Le client 1 prend le PL de Granit, le client 2 le SL de Berkut. L'insertion se fait sur l'axe Bleu.

- **Lobby :**
  - 15 slots, rôles des 3 groupes ;
  - grades (PL CAPTAIN, SL LIEUTENANT) ;
  - R-148 pour tous, R-168 pour le PL, le RTO et les SL ;
  - Orion et chargeurs du PL, caisses PK de l'AMG, sac et kit du Medic ;
  - fréquences prévues par slot.
- **Mise en place :**
  - entités nommées présentes, aucun drapeau levé ;
  - 78 IA, limite d'IA à 256 ;
  - tourelles des véhicules armées ;
  - pas d'opposition sur les axes, intel dans l'hôtel ;
  - un module d'appui feu avec 5 missions.
- **Partie :**
  - fréquences réellement réglées sur les radios des 2 joueurs ;
  - insertion refusée au SL, acceptée au PL, et le SL est emmené ;
  - drapeau `Arrivee_Bleu` et 16 IA sur l'axe ouest, rien sur les autres axes ;
  - emplacement M2HB de PR3 armé.
- **Appui feu :**
  - accès selon la R-168 ;
  - refus sur la place Lénine ;
  - une mission consommée, refus tant que les mortiers tirent.
- **Renforts :**
  - le PL va à l'hôtel, `GO_REINF` doit se lever environ 300 s plus tard ;
  - les 3 groupes de « Bloc » vont à leurs points ;
  - 4 vagues de 3 QRF à l'heure prévue, plus rien après 1100 s et `GO_REINF` effacé ;
  - pour chaque groupe : arrivée à son point, ou position où il s'est bloqué ;
  - nombre maximal d'IA, FPS du serveur pendant la phase.
- **Comportement :**
  - les patrouilles bougent ;
  - les défenseurs tiennent leur position (avertissement au-delà de 50 m) ;
  - les tireurs aux fenêtres ne descendent pas (avertissement au-delà de 2,5 m).

Ce test ne couvre pas, et reste donc à faire à la main :
- l'audio des radios ;
- le visuel : briefing, marqueurs, interface de l'appui feu, fondu ;
- le jeu dans les bâtiments ;
- la difficulté ;
- les outils GM ;
- la version publiée sur un vrai serveur.
