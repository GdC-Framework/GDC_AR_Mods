# GDC AR Lib

[English](README.md) | Français

Bibliothèque de fonctions pour les missions de la communauté Grèce de canards, destinée aux créateurs de missions.

Pour l'utiliser, il suffit de mettre GDC AR Lib en dépendance de ton addon, ou de le cocher dans « Open With Addons » au lancement de Workbench.

Elle dépend de TILW et de Coalition VON. Elle ne dépend d'aucun lobby : elle marche avec Reforger Lobby comme avec un autre.

Les guides des créateurs de missions sont sur le [wiki de GDC](https://wiki.grecedecanards.fr/arma:createurs_de_missions:arma_reforger:start), en français.

## Sommaire

- [Joueurs](#joueurs) : téléportation avec ellipse temporelle, appui feu virtuel au mortier
- [Carte](#carte) : marqueurs de zones affichables sur la carte, marqueurs affichables sur la carte
- [Radios](#radios) : radios par slot
- [IA](#ia) : IA "fixes" qui tiennent leur position, patrouille aléatoire dans une zone, artillerie servie par IA, groupe d'IA toujours actif
- [Logique de mission](#logique-de-mission) : déclencheur sur flag TILW, entité qui suit le joueur le plus proche

## Joueurs

### Téléportation avec ellipse temporelle

Prefab : `Prefabs/Teleport/GDC_Teleport.et`, à poser en entité racine à côté de l'objet servant de point de départ (par exemple un drapeau), jamais en enfant de celui-ci.

- **Destination :** le nom d'une entité du monde. Les joueurs arrivent répartis autour d'elle.
- **Mode `INDIVIDUAL` :** chaque joueur utilise l'action et part seul.
- **Mode `GROUP` :** seul le chef de groupe voit l'action. Il emmène les joueurs de son groupe présents dans un rayon réglable autour du module.
- **Mode `ALL_PLAYERS` :** seul un joueur du grade minimum réglé voit l'action. Il emmène tous les joueurs présents dans le rayon, quel que soit leur groupe.
- **Dans les modes `GROUP` et `ALL_PLAYERS` :** les IA, les joueurs morts ou en véhicule ne partent pas.
- **Ligne au sol :** optionnelle, dans les modes `GROUP` et `ALL_PLAYERS`. Une ligne blanche tracée au sol en jeu montre le rayon, pour que les joueurs voient où se rassembler. Sa largeur (0,15 m par défaut) et son matériau se règlent. Elle suit le terrain seulement : les routes, les sols de bâtiment et l'herbe haute la cachent. Dans le World Editor, le même cercle s'affiche quand le module est sélectionné.
- **Ellipse :** durées du fondu, de l'écran noir et du retour de l'image. Si les trois sont à 0, la téléportation est immédiate.
- **Texte :** optionnel, affiché sur un léger voile, par exemple « Deux heures plus tard... ».
- **Image :** optionnelle, centrée sur le noir, limitée à une part de l'écran (60 % par défaut) et jamais agrandie au-delà de sa résolution native.
- **Son :** les sons du jeu suivent le fondu, ce qui se désactive. La voix et la radio ne sont pas coupées.
- **Heure :** optionnelle, l'heure de jeu prend la valeur réglée (heure et minutes) quand l'écran des voyageurs est noir. Elle change pour tous les joueurs du monde, même ceux qui ne partent pas, et seulement à la première utilisation du module. La météo ne change pas.

### Appui feu virtuel au mortier

Prefab : `Prefabs/Support/GDC_FireSupport_Mortar.et`. Les obus sont simulés, sans pièce ni servant. La position du module tient lieu de position des tubes pour le temps de vol et la portée.

Les joueurs demandent le tir depuis un panneau ouvert par le menu radial de la carte. Ils y choisissent la munition, le nombre d'obus et la dispersion, dans les limites fixées par le module.

- **Désignation de la cible :** `ARCADE` par clic sur la carte, avec marqueur et zone d'impact affichés, ou `MILSIM` par coordonnées saisies à la main, sans rien sur la carte.
- **Accès :** grade minimum et/ou objet à porter. Si les deux sont définis, les deux sont exigés. Sans eux, le joueur ne voit pas l'appui.
- **Limites :** nombre de missions, délai entre deux missions, zones de tir autorisées ou interdites.
- **Portée :** les anneaux de portée de chaque munition sont visibles dans le World Editor. Un symbole de mortier peut aussi être affiché sur la carte du jeu.

## Carte

### Marqueurs de zones affichables sur la carte

Prefab : `Prefabs/Markers/GDC_Marker_Area.et`, une polyligne affichable sur la carte du jeu avec un contour et, si elle est fermée, un remplissage. Couleurs, épaisseur et opacité sont réglables. Elle sert aussi à définir les zones de tir de l'appui au mortier et à définir la zone d'une patrouille aléatoire.

### Marqueurs affichables sur la carte

Prefabs `Prefabs/Markers/GDC_Marker_Icon_*.et`, un par atlas d'icônes : `Tactical` (icônes tactiques de la carte), `Drawn` (les mêmes, au style dessiné à la main), `Tasks` (tâches), `Topographic` (lieux et repères de la carte), `UnitsOpfor`, `UnitsBlufor` et `UnitsIndfor` (types d'unités). Le nom de l'icône se recopie depuis l'atlas (ouvrir le fichier `.imageset` réglé dans le prefab).

Réglages :

  - couleur (de l'icône et de son libellé),
  - taille fixe à l'écran ou en mètres (l'icône suit alors le zoom, avec une taille minimale),
  - rotation avec l'entité pour les flèches,
  - libellé sous l'icône (sa taille suit celle de l'icône, et donc le zoom quand la taille est en mètres : elle se règle par rapport à la largeur de l'icône, 0,4 par défaut, avec une taille minimale à l'écran),
  - description au survol,
  - factions qui voient le marqueur (toutes si la liste est vide).

## Radios

### Radios par slot

Fréquences des radios courte et longue portée, définies par slot sur les groupes jouables (`SCR_AIGroup`), avec Coalition VON. Un slot peut avoir plusieurs radios. Une fréquence longue portée commune peut s'appliquer aux membres du groupe sans fréquence propre.

## IA

### IA "fixes" qui tiennent leur position

Prefab : `Prefabs/AI/Waypoints/GDC_AIWaypoint_HoldPosition.et`, un waypoint Defend dont les soldats restent dans son rayon (Completion Radius, 2 m par défaut) même sous le feu : ils tirent, changent de posture et se soignent, mais ne vont pas chercher un couvert ailleurs, ne reculent pas et ne vont pas enquêter.

Pour une tranchée ou un poste posés par la mission : poser un poste (`PatrolPoint_ObservationPoint` ou `LoiterPoint_LeanLeft/Right`) par soldat, dans le rayon. Les soldats y sont téléportés au départ (FastInit). Option : fuir les grenades, puis revenir. Le réglage `GDC_AIHoldPositionSetting` peut aussi s'ajouter aux Settings d'un autre waypoint.

### Patrouille aléatoire dans une zone

Prefab : `Prefabs/AI/Waypoints/GDC_AIWaypoint_RandomPatrol.et`, un waypoint pour groupes d'IA. Le groupe marche jusqu'à un point tiré au hasard dans une polyligne du monde, s'y arrête, puis en choisit un autre, sans fin.

- **Zone Polyline Name :** le nom d'une polyligne du monde, d'au moins 3 points et dont les côtés ne se croisent pas. Son dernier point rejoint le premier. Pour la tracer : outil Vector (touche V) du World Editor, puis New Polyline. La polyligne n'est visible que dans le World Editor, pas en jeu.
- **Min Distance :** distance minimale jusqu'au point suivant (100 m par défaut), pour que la patrouille traverse sa zone. Dans une zone trop petite pour cela, le point le plus éloigné trouvé est pris.
- **Max Slope :** pente la plus forte où le groupe est envoyé (30° par défaut). Les points dans l'eau sont aussi écartés.
- **Min Wait / Max Wait :** durée de l'arrêt à chaque point, tirée entre les deux (de 0 à 20 s par défaut). Les deux à 0 : pas d'arrêt.
- **Move Waypoint Prefab :** waypoint utilisé pour chaque déplacement. Patrol (par défaut) fait marcher le groupe, Move le fait courir.
- **Jamais terminé :** comme un waypoint Cycle, les waypoints placés après lui dans la liste du groupe ne sont jamais atteints.
- **Plusieurs groupes** peuvent partager un même waypoint, chacun avec ses propres points, y compris des groupes créés en cours de mission qui le reçoivent par son nom.
- **Point inaccessible :** il est abandonné au bout d'un moment (2 minutes au moins, plus pour un point lointain), et un autre est tiré.
- **Sans polyligne valide,** le waypoint se comporte comme un simple waypoint Patrol, et une erreur est écrite dans le log.

### Artillerie servie par IA

Prefab : `Prefabs/AI/Artillery/GDC_ArtilleryFireSupport.et`, tirs de mortier servi par des IA, déclenchés par un flag de mission TILW.

### Groupe d'IA toujours actif

`GDC_ForceGroupActiveLODComponent` garde un groupe d'IA en simulation complète, quelle que soit la distance aux joueurs.

## Logique de mission

### Déclencheur sur flag TILW

`GDC_CustomTriggerConditionsTilwFlag`, condition personnalisée d'un déclencheur Scenario Framework : il se déclenche quand un flag de mission TILW est posé, ou retiré.

### Entité qui suit le joueur le plus proche

`GDC_FollowNearestPlayerEntity` place une entité sur le joueur le plus proche d'une référence, à intervalle réglable.

## Licence

Arma Public License Share Alike (APL-SA), © 2025-2026 tanin69 / Grèce de canards. Détail et exceptions : [LICENSING.md](../../LICENSING.md).
