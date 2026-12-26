# Config serveur (GDC Mission Maker Tools)

[English](GDC_ServerConfig.md) | Français

Le plugin **Server Config** écrit la config du serveur dédié pour la mission ouverte : le modèle du groupe, avec le scénario et la liste des mods de la mission. Donnez le fichier aux admins du serveur : le serveur charge alors exactement les mods dont la mission a besoin, dans le bon ordre.

## Utilisation

1. Ouvrez le monde de mission, avec tous les mods qu'il utilise chargés, et enregistrez-le.
2. Lancez **Plugins > GDC > Server Config**.
3. Saisissez le nom court de la mission utilisé dans le nom du fichier (par défaut le nom du fichier du monde), puis **Write**.
4. Le Workbench demande l'autorisation d'exécuter le script (le plugin lit les dépendances des mods téléchargés) : répondez **Yes to All**.
5. Lisez le récapitulatif : le fichier écrit, chaque mod et pourquoi il est listé, les changements par rapport au fichier précédent, et les avertissements.

Relancez-le dès que les mods de la mission changent, ou avant d'envoyer la mission aux admins du serveur : le récapitulatif montre ce qui a changé.

## Le fichier

`[RL-]<terrain>-<nom court>.json`, par exemple `RL-Kolguyev-Ca_Flume.json`. `RL-` marque une mission sous Reforger Lobby. Le terrain est le nom du monde parent (Eden s'écrit Everon, Cain Kolguyev).

Il va dans un dossier `_ServerConfigs` à côté du dossier de l'addon de la mission, sous le chemin du monde sans `worlds/`. Pour le monde `worlds/tanin69/Ca Flume/Ca_Flume.ent` de l'addon `GDC_AR_Missions/GDC_Missions` : `GDC_AR_Missions/_ServerConfigs/tanin69/Ca Flume/`. Ce dossier est hors de l'addon : il n'est jamais publié avec la mission.

Le plugin remplit deux champs du modèle :

- `scenarioId` : le header de la mission (`.conf`) qui désigne le monde ;
- `mods` : la liste des mods.

Tout le reste vient tel quel du modèle (`Configs/GDC MM/ServerTemplate.json`) : réglages d'ACE et de Coalition VON, distances de vue, nombre de joueurs (30, indicatif). `<RCON_PASSWORD>`, `<GAME_PASSWORD>` et `<ADMIN_PASSWORD>` sont à remplacer : les vrais mots de passe restent sur le serveur.

## La liste des mods

| Ordre | Mods |
|---|---|
| 1 | Le terrain |
| 2 | Les mods propres à la mission (véhicules, bâtiments…) |
| 3 | GDC Core |
| 4 | PSCore et Reforger Lobby |
| 5 | GDC RL Fixes, GDC AR Lib, GDC Equipment |
| 6 | L'addon de la mission |

- **Les mods propres à la mission** sont ceux qui fournissent ce qu'elle utilise : prefabs de ses entités, ressources de leurs propriétés, fichiers de l'addon de la mission. Un mod déjà apporté par un autre mod de la liste n'est pas listé.
- **Aucune version n'est écrite** : le serveur charge la dernière version de chaque mod, comme votre Workbench quand il est à jour. Testez la mission peu avant chaque séance, la première fois comme quand vous la rejouez.
- **Si une mise à jour casse une mission** : ajoutez `"version": "<dernière bonne version>"` à ce mod dans la config du serveur, et retirez-la une fois le problème réglé. Un serveur donne sa dernière version à une dépendance non listée, même quand le mod qui en a besoin a une version fixée : listez aussi la dépendance si besoin.
- **Ce qu'apportent les mods du socle** (ACE, Coalition VON, TILW…) n'est jamais listé : le groupe le tient à jour.

## Messages

**Erreurs** (rien n'est écrit) :

- *open the mission world and save it first* : le monde n'a jamais été enregistré.
- *the mission addon is not a project on this computer* : la mission vient d'un mod téléchargé. Ouvrez-la depuis son projet.
- *the mission loads Reforger Lobby Community* : le plugin n'écrit de config que pour Reforger Lobby. Gardez la config serveur actuelle de la mission, ou passez la mission sous Reforger Lobby.

**Avertissements** (le fichier est écrit, vérifiez-le) :

- *no mission header (.conf) points to this world* : `scenarioId` reste `<SCENARIO_ID>`. Créez le header de la mission, puis relancez le plugin.
- *resource(s) found in no loaded addon* : un mod utilisé par la mission n'est pas chargé, il manque donc à la liste. Lancez Check Mission, chargez le mod, relancez le plugin.
- *no published version found* (seulement avec une règle qui fixe des versions) : le mod est un projet local, pas un mod téléchargé. Il est listé sans version.
- *… brings …, which then loads before ACE All in One* : un mod de la mission apporte Coalition VON ou Reforger Lobby avant ACE. Prévenez les admins du groupe.

## Dépendances de la mission

Ne donnez pas de dépendances en dur à votre addon de mission, terrain compris : la liste du serveur apporte les mods de chaque mission, dans le bon ordre. Une dépendance en dur d'un addon qui contient plusieurs missions est chargée avec chacune d'elles. Seul un addon fait pour un seul terrain peut déclarer ce terrain.

## Limite connue

Un mod qui n'apporte que des scripts (une classe d'entité ou de composant, sans prefab ni autre ressource) n'est pas repéré. Chez GDC, ces classes viennent du socle : TILW par GDC AR Lib, Coalition VON par GDC Core. Si votre mission en utilise un autre, vérifiez qu'il est dans la liste.

## Votre propre règle

La règle est une config : celle de GDC est `Configs/GDC MM/ServerMods.conf`, en lecture seule comme tout l'addon. Elle fixe le modèle, les mods du socle, les lobbies, les versions à fixer (aucune chez GDC), les mods jamais listés ou refusés, la contrainte d'ordre de chargement (ACE) et les noms des terrains. Pour la modifier :

1. Dans le Resource Browser, clic droit sur `ServerMods.conf` > **Create Inherited File**, dans votre addon **GDC Mission Maker Local** (créé par [Update MM Libraries](GDC_MMLibraries.fr.md), jamais publié).
2. Ne changez que ce dont vous avez besoin. Chaque champ est décrit dans l'éditeur. Pour un autre modèle, copiez `ServerTemplate.json` dans le même addon et faites-le désigner par la règle.
3. Sélectionnez la nouvelle config dans **Plugins > Settings > Server Config**.
