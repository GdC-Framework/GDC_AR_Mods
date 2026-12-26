# Synchronisation des mods du Workbench

Le launcher du jeu met à jour ses mods (`Documents/My Games/ArmaReforger/addons`), mais le Workbench garde ses propres copies (`Documents/My Games/ArmaReforgerWorkbench/addons`), mises à jour seulement à la main. Ce script recopie dans le Workbench les versions du jeu.

## Utilisation

Fermer le jeu et le Workbench, puis double-cliquer sur `sync_workbench_mods.bat`. Le script affiche le plan et demande confirmation avant de copier.

En ligne de commande :

```
python sync_workbench_mods.py --dry-run   # plan seul
python sync_workbench_mods.py --yes       # sans confirmation
```

## Règles

- Le jeu fait référence. Quand un mod est présent des deux côtés et que sa version est plus récente côté jeu, le dossier du Workbench est entièrement remplacé : il ne reste aucun ancien `.pak`.
- Une dépendance absente du Workbench (par exemple une nouvelle dépendance d'un mod mis à jour) est copiée aussi.
- Rien d'autre n'est copié ni supprimé : les mods présents seulement côté jeu et les projets locaux ne sont pas touchés.
- Ne sont signalés qu'à titre d'information : un mod plus récent côté Workbench, une copie de jeu incomplète (téléchargement en cours), une dépendance absente des deux côtés, un `.pak` obsolète resté dans le Workbench.

Un mod qui change d'ID de projet en se mettant à jour (par exemple WCS_JLTV, dont l'ID est passé de `JLTV` à `WCS_JLTV`) reste synchronisé, car la comparaison se fait sur le GUID Workshop. En revanche, les scripts ou les lignes de commande qui l'appellent par son ancien ID doivent être corrigés.

La copie passe par un dossier temporaire (`.sync_new`), puis l'ancien dossier est remplacé : un échec en cours de copie laisse l'ancienne version en place.

## Supervision des mods

La supervision encadre la synchro pour savoir ce qui a changé dans les mods dont dépend GDC et si rien n'a cassé. Claude la mène via le skill `gdc-mod-supervision` (`.claude/skills/`), qui publie ensuite un rapport pour les admins GDC. Elle repose sur deux choses :

- les outils du serveur MCP [gdc-enfusion-mcp](https://github.com/GdC-Framework/gdc-enfusion-mcp), pour ce qui n'est pas propre à GDC :
  - `addon_snapshot` garde une copie des mods avant que la synchro les remplace (fichiers texte, liste des fichiers, GUID, dépendances), dans `%LOCALAPPDATA%\gdc-enfusion-mcp\snapshots`. Sans elle, on ne peut plus comparer : la synchro remplace tout le dossier. Elle garde aussi un mod téléchargé ailleurs, par exemple une ancienne version récupérée sur le Workshop, qui en garde les 50 dernières ;
  - `addon_diff` compare deux versions d'un mod : fichiers et classes changés, GUID, dépendances, et, pour un projet GDC donné, les classes qu'il modifie ou dont il hérite et que la mise à jour a changées, les ressources qu'il référence et que le mod a supprimées, les fichiers qu'il remplace ;
  - `addon_exposure` dit ce qu'un projet GDC utilise dans un mod : c'est ce qui décide s'il vaut la peine de télécharger l'ancienne version ;
  - `mod_conflicts` cherche les conflits entre les mods d'une liste de serveur, dans l'ordre de chargement que le jeu en tire, addons GDC compris : une même fonction modifiée par plusieurs mods dont un n'appelle pas la version précédente (celles chargées avant lui ne s'exécutent jamais), une même propriété réglée différemment dans un prefab ou une config, un fichier remplacé en bloc (matériau, particules, animation). Les mods d'une même famille (ACE, RHS, WCS, PSCore et Reforger Lobby, GDC : `families` dans `supervision/config.json`) se coordonnent entre eux : leurs conflits internes ne sont pas signalés. La détection de l'appel à la version précédente est textuelle : un appel sous condition compte comme un appel. La sortie de la dernière supervision est gardée dans `supervision/conflicts.txt`, pour repérer les nouveaux conflits ;
- `mod_supervision.py`, pour ce qui est propre à GDC. Il se lance avec l'interpréteur de gdc-enfusion-mcp :

```
C:/Dev/Enfusion/gdc-enfusion-mcp/.venv/Scripts/python.exe mod_supervision.py scope    # mods supervisés
C:/Dev/Enfusion/gdc-enfusion-mcp/.venv/Scripts/python.exe mod_supervision.py before   # AVANT la synchro
C:/Dev/Enfusion/gdc-enfusion-mcp/.venv/Scripts/python.exe mod_supervision.py after    # APRÈS la synchro
C:/Dev/Enfusion/gdc-enfusion-mcp/.venv/Scripts/python.exe mod_supervision.py save     # versions vues, une fois le rapport publié
```

- **Périmètre** : les projets GDC listés dans `supervision/config.json` (`roots`) et toutes leurs dépendances, plus les mods listés dans `extra` avec leurs dépendances : des mods qu'aucun projet GDC n'exige mais que nos missions chargent, comme le Reforger Lobby d'origine (PSCore suit comme dépendance).
- **`before`** montre ce que la synchro va remplacer, et pour chaque mod si `addon_snapshot` en a déjà gardé la version actuelle.
- **`after`** compare avec les versions de la dernière supervision (`supervision/state.json`) et écrit `report.json` : mods mis à jour (avec le changelog publié et si l'ancienne version a été gardée), mods entrés dans le périmètre, `.pak` obsolètes, versions de dépendances insuffisantes, mods absents de la liste de `Tools/MissionTests` (sauf ceux que `config.json` y déclare absents exprès : `not_in_mission_tests`, jamais chargés, et `mission_tests_via_dependency`, chargés par une dépendance), écarts à la règle des listes.
- **`candidate <dossier>`** : supervision préventive d'un mod qui n'est pas encore dans le modset (dossier téléchargé, ses dépendances à côté). Elle liste ses dépendances (déjà dans le modset, nouvelles, manquantes) et ce qu'il modifie dans le jeu (scripts, classes modifiées, fichiers du jeu de base), puis affiche l'appel à `mod_conflicts` (la liste globale, le candidat ajouté à la fin) et la commande du test de compilation avec le candidat (`-ExtraAddonsDir`, `-ExtraAddons` de `run_mission_test.ps1`). Usage local, rien n'est publié.
- **`order [listes]`** vérifie des listes de mods de serveur par rapport à la règle des listes. Cette règle est la config de MM Tools `Configs/GDC MM/ServerMods.conf` (dépôt GDC_MM_Tools, cloné à côté de celui-ci), la même que celle du plugin *Server Config* qui écrit les configs serveur des missions ; seul l'ordre des dépendances de GDC Core reste dans `supervision/config.json`. Sans argument, `order` vérifie les listes `_ServerConfigs` du dépôt ; avec `--apply`, elle les réécrit d'abord selon la règle. La règle :
  1. le terrain ;
  2. les mods propres à la mission, sans les dépendances qu'ils apportent ;
  3. GDC Core, puis PSCore et le lobby (missions Reforger Lobby seulement), puis GDC AR Lib, GDC Equipment ;
  4. le mod de la mission en dernier.

  Le lobby est un choix de mission (les missions COE2 ne le chargent pas) : dans la liste d'une mission Reforger Lobby, PSCore, le lobby et GDC RL Fixes sont écrits à la suite : s'il en manque un, c'est signalé. Aucune version n'est fixée depuis le 26/12/2026, car chaque mission est retestée avant d'être jouée. Une `version` ajoutée à la main pour dépanner est gardée par `--apply`, même quand un autre mod de la liste apporte ce mod.

  Coalition VON, Reforger Lobby et PSCore doivent se charger après ACE, et GDC Core doit garder ACE avant Coalition VON dans ses dépendances. `after` fait aussi ces vérifications. `mod_conflicts` prend l'ordre de la liste globale du dépôt (`GDC_AR_Missions/_ServerConfigs/addons.json`), rangée selon cette règle, ou celui de la config serveur d'une mission.
