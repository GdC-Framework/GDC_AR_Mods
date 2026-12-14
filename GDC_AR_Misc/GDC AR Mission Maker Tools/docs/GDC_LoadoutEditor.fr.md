# Éditeur de loadout des joueurs (GDC Mission Maker Tools)

[English](GDC_LoadoutEditor.md) | Français

Le **GDC Loadout Editor** est un outil du World Editor qui permet de modifier le loadout d'un prefab de personnage sans ouvrir ses composants un par un : tenue, armes, équipements (jumelles, montre) et inventaire. Il est pensé pour préparer rapidement les rôles joueurs d'une mission. L'outil :

- affiche tout le loadout sur un seul panneau, avec les noms des slots et des prefabs ;
- montre chaque poche, pochette ou sac avec sa capacité réelle (volume, emplacements, poids) et signale ce qui ne rentrera pas en jeu ;
- sait répartir automatiquement une liste d'objets (chargeurs, grenades, soins…) dans l'équipement porté ;
- affiche le poids total du loadout et le remplissage de chaque équipement ;
- affiche et règle dans une seule boîte les chargeurs de rechange de chaque arme ;
- liste, comme un arsenal, l'équipement des mods chargés qui convient à chaque slot du personnage (catalogue) ;
- copie un loadout sur plusieurs autres prefabs d'un coup ;
- fonctionne avec les prefabs vanilla, RHS ou GDC, pourvu qu'ils soient dans un projet modifiable.

L'outil est fourni par l'addon **GDC Mission Maker Tools**. Il n'ajoute rien au jeu : il modifie uniquement des prefabs dans le Workbench. Inutile d'ajouter cet addon en dépendance d'une mission : chargez-le pour éditer, en le cochant dans « Open With Addons » au lancement du Workbench.

## Avant de commencer

- L'addon **GDC Mission Maker Tools** doit être chargé dans le Workbench, ainsi que **tous les mods dont provient l'équipement** du personnage (RHS par exemple). Sans eux, l'outil ne peut pas lire l'équipement : il le signale et refuse d'appliquer des modifications.
- Un **monde doit être ouvert** dans le World Editor (n'importe lequel, un monde de test suffit).
- Le prefab à modifier doit se trouver **dans un de vos projets** (votre mod de mission par exemple). Les prefabs du jeu de base et des mods compilés (RHS, mods du Workshop) sont en lecture seule.

> **Astuce** — Pour modifier un soldat RHS ou vanilla, créez d'abord **votre propre prefab** à partir de celui-ci dans votre mod de mission (depuis le Resource Browser, en créant un prefab hérité ou une copie), puis éditez ce nouveau prefab avec l'outil. Rangez-le dans un dossier propre à votre mission, par exemple `VotreModDeMission/Prefabs/Characters/MaMission/`.

## Ouvrir l'outil

Dans le World Editor, cliquez sur l'icône **valise** de la barre d'outils. Le panneau de l'outil s'ouvre à droite.

## Le déroulé en 4 étapes

1. **Choisir le personnage** : dans la section **Character**, sélectionnez le prefab dans le champ **Prefab**, puis cliquez sur **Load**. Le panneau se remplit avec le loadout du prefab. La console indique le fichier qui sera modifié, ou que le prefab est en lecture seule.
2. **Modifier** le loadout dans les sections **Worn**, **Weapons**, **Equipment** et **Inventory** (voir ci-dessous).
3. Cliquer sur **Apply** : les modifications sont appliquées au prefab. Une barre de progression s'affiche pendant l'opération.
4. **Sauvegarder** : l'outil propose alors **Save world** (sauvegarde le monde et le prefab, comme Ctrl+S) ou **Later**. Tant que le monde n'est pas sauvegardé, le fichier du prefab n'est pas modifié sur le disque.

> **Important** — **Save world** sauvegarde aussi toutes les autres modifications en cours du monde ouvert, exactement comme Ctrl+S.

Tant que vous n'avez pas cliqué sur **Apply**, rien n'est écrit : un nouveau **Load** annule toutes vos modifications.

## Les sections du panneau

### Worn (tenue)

Un élément par slot de vêtement du personnage (`HAT`, `JACKET`, `PANTS`, `VEST`, `BACK`…), avec le prefab porté. Changez le prefab pour changer la tenue, videz-le pour retirer le vêtement. Les slots sont lus dans le prefab : les slots ajoutés par les mods (brassard, lunettes…) apparaissent aussi, et un slot vide est listé quand même (`BACK` sans sac, par exemple).

N'ajoutez pas de ligne (bouton **+**) et n'en supprimez pas, ni ici ni dans **Weapons**, **Equipment** ou **Inventory** : chaque ligne correspond à un slot ou à un rangement du prefab. Pour ajouter un sac, choisissez-le dans la ligne `BACK` ; pour l'enlever, videz cette ligne.

> **Important** — Après un changement de veste, de sac, de pantalon ou de gilet, cliquez sur **Refresh Containers** pour mettre à jour la liste des conteneurs de l'inventaire (voir [Changer de tenue](#changer-de-tenue)).

### Weapons (armes)

Un élément par emplacement d'arme du personnage, par exemple `WEAPON SLOT 0 (PRIMARY)`, `WEAPON SLOT 2 (SECONDARY)`, `GRENADE SLOT 3 (GRENADE)`. Choisissez l'arme ou la grenade de chaque emplacement, ou videz-le.

L'outil ne gère pas les accessoires d'une arme (lunette, silencieux…) : choisissez directement une **variante d'arme** déjà équipée.

### Equipment (équipements)

Les emplacements d'équipement du personnage, comme `BINOCULARSLOT` (jumelles) et `WRISTWATCHSLOT` (montre).

### Inventory (inventaire)

Un **conteneur** par rangement de l'équipement porté : la veste, le pantalon, le sac, et chaque pochette du gilet. Dépliez un conteneur pour voir et modifier ses objets (**Items**) : un prefab et une quantité par ligne. Mettre la quantité à 0 retire l'objet.

Le titre de chaque conteneur se lit ainsi :

```
VEST > m67_2 (Pouch_Filbe_M67_Base)  ·  1 item, 1 / 1 slots
```

- à gauche, le rangement : l'équipement porté (en majuscules), la pochette et son prefab ;
- après le point, le contenu et la capacité.

Sous le titre, la ligne **Fill** montre le remplissage du conteneur, pour la plus remplie de ses limites (volume, emplacements ou poids) :

```
██████████░░░░░░░░░░  54 %  volume
❗ ████████████████████  115 %  volume
```

`❗` marque la barre quand le conteneur est en alerte, comme dans son titre. Dans une pochette à emplacements, seuls les objets acceptés par les emplacements comptent. La barre n'est pas modifiable : elle est mise à jour par chaque bouton de l'outil. Après une modification des objets à la main, cliquez sur **Refresh Containers**. Le placement automatique, les rangements absents de l'équipement actuel et ceux dont la capacité est inconnue affichent `no fill` et la raison.

Il existe deux sortes de rangements :

| Type | Exemples | Capacité affichée | Ce qui compte en jeu |
|---|---|---|---|
| **À volume** | veste, pantalon, sac, gilet d'un seul tenant, certaines pochettes | `860 / 1600` (volume occupé / volume max) et, si défini, `1.2 / 10.0 kg` | le volume, le poids max et la taille max d'un objet |
| **À emplacements** | la plupart des pochettes de gilet RHS | `2 / 2 slots` | un seul objet par emplacement, et **seulement les types d'objets acceptés** (par exemple une pochette M67 n'accepte qu'une grenade à fragmentation) |

Beaucoup de gilets ne contiennent rien eux-mêmes : ils ne font que porter leurs pochettes. C'est le cas du ceinturon ALICE, du harnais soviétique et des gilets RHS ou Pattern 69. En jeu, l'inventaire les montre comme un seul rangement qui regroupe leurs pochettes ; l'outil, lui, n'affiche que les pochettes. Un objet qui vise le gilet lui-même n'est pas créé en jeu : son conteneur porte l'alerte `NOT SPAWNED: HOLDS NOTHING ITSELF`. **Fix Overflow** range ces objets ailleurs, **Refresh Containers** les déplace dans **Items To Distribute**. Les sacs ALICE et Pattern 69 ont un vrai compartiment en plus de leurs pochettes : ils restent des rangements à volume.

Les derniers conteneurs de la liste sont particuliers :

- **AUTOMATIC PLACEMENT** : les objets placés ici n'ont pas de destination précise ; c'est le jeu qui les range où il trouve de la place. Il est toujours en fin de liste.
- Les conteneurs dont le titre est un chemin (par exemple `Vest/Vest_PCGen_III_rifleman_filbe.et/nerd/Pouch_PCGEN3_ifak.et`) visent une pochette **qui n'est pas sur l'équipement actuel**. Leurs objets ne seront pas créés en jeu à cet endroit.

### Les alertes

| Icône | Message | Signification |
|---|---|---|
| ❗ | `OVER CAPACITY +240 (+15 %)`, `OVER CAPACITY +2 items` | Trop d'objets pour le volume ou le nombre d'emplacements, avec l'excédent : le surplus ne sera pas créé. |
| ❗ | `OVERWEIGHT +1.2 kg` | Le poids maximum du rangement est dépassé, avec l'excédent (le contenu des pochettes accrochées compte). |
| ❗ | `NOT ACCEPTED: <objet>` | Ce type d'objet n'est pas accepté par cette pochette (un chargeur dans une pochette à grenade par exemple). |
| ❗ | `TOO LARGE: <objet>` | L'objet est plus grand que ce que le rangement accepte. |
| ❗ | `NOT SPAWNED: HOLDS NOTHING ITSELF` | Les objets visent un gilet qui ne contient rien lui-même (ceinturon ALICE par exemple) : le jeu ne les crée pas. |
| ⚠ | `NOT ON CURRENT GEAR` | Le rangement visé n'existe pas sur l'équipement porté. |
| 🟡 | `AUTOMATIC PLACEMENT` | Des objets sont en placement automatique : le jeu décidera où ils vont. |

L'icône se place en début de ligne pour repérer les problèmes d'un coup d'œil. Le détail de chaque alerte est aussi écrit dans la console du Workbench.

L'arme principale (emplacement d'arme 0) affiche ses chargeurs de rechange dans l'inventaire, par exemple `WEAPON SLOT 0 (PRIMARY) · 6 SPARE MAGAZINES`, ou `⚠ NO SPARE MAGAZINE`. Un chargeur compte s'il va dans l'arme (même puits de chargeur) ; celui qui est engagé dans l'arme ne compte pas.

Check Mission (Ctrl+Alt+C) fait les mêmes contrôles sur tous les slots jouables de la mission : loadouts qui débordent (règle 3.5), armes principales sans chargeur de rechange (règle 3.6) et prefabs introuvables (règle 3.7). L'éditeur de loadouts en donne ensuite le détail.

## Changer de tenue

Quand vous changez un vêtement dans **Worn**, cliquez sur **Refresh Containers**. L'outil adapte alors l'inventaire au nouvel équipement :

1. chaque conteneur est rattaché au rangement équivalent du nouvel équipement : même nom d'emplacement (`radio` → `radio`), ou à défaut **même modèle de pochette** s'il n'y en a qu'un ;
2. les objets qui ne trouvent aucun rangement équivalent sont déplacés dans **Items To Distribute** (section **Automatic Distribution**), et la console liste ce qui a été déplacé.

Vous pouvez ensuite les répartir avec **Distribute Items** (voir ci-dessous) ou les placer à la main.

> **Attention** — Les objets restés dans **Items To Distribute** ne font pas partie du loadout : si vous cliquez sur **Apply** sans les distribuer, ils sont retirés du personnage.

## Répartir automatiquement les objets

La section **Automatic Distribution** permet de ranger une liste d'objets sans choisir chaque pochette à la main.

1. (Facultatif) **Clear Inventory** vide tout l'inventaire du panneau, après confirmation. Rien n'est écrit avant **Apply**.
2. Ajoutez les objets dans **Items To Distribute** (bouton **+**, puis un prefab et une quantité par ligne).
3. Réglez si besoin **Distribution Order** : l'ordre dans lequel l'équipement est rempli, sous forme de noms de slots séparés par des virgules. Par défaut : `Vest,ArmoredVest,Jacket,Pants,Back`.
4. Cliquez sur **Distribute Items**.

Pour chaque objet, l'outil cherche d'abord une **pochette à emplacements** libre qui accepte ce type d'objet (une grenade va dans une pochette à grenade), puis un **rangement à volume** qui a encore la place, en respectant le volume, le poids et la taille maximum. Ce qui ne rentre nulle part est mis en **AUTOMATIC PLACEMENT** et signalé dans la console. La liste **Items To Distribute** est vidée une fois la répartition faite.

Vérifiez le résultat dans **Inventory**, puis cliquez sur **Apply**.

## Désengorger les rangements trop pleins

Quand des conteneurs affichent `❗` (trop pleins, trop lourds, objet refusé ou trop grand), cliquez sur **Fix Overflow** :

1. dans chaque rangement au-delà de ses limites, l'outil garde les objets dans leur ordre tant qu'ils tiennent, et retire le reste (les derniers de la liste d'abord). Les objets refusés quelle que soit la place (type non accepté, trop grand) sont retirés aussi, comme tous ceux qui visent un gilet qui ne contient rien lui-même ;
2. les objets retirés sont rangés dans les rangements qui ont de la place, dans l'ordre de **Distribution Order**, comme avec **Distribute Items** (pochettes compatibles d'abord). Mettez `Back` en premier dans **Distribution Order** pour remplir le sac d'abord ;
3. les objets qui ne tiennent nulle part vont dans **Items To Distribute** : retirez-en, ou changez d'équipement et cliquez sur **Distribute Items**.

Quand un équipement dépasse son poids maximum à cause des pochettes qui y sont accrochées, ce sont les pochettes qui cèdent d'abord ; les objets de l'équipement lui-même ne bougent que s'ils dépassent la limite à eux seuls. Les rangements dans leurs limites ne sont pas modifiés. La console liste chaque déplacement, par exemple `2 x Mag_STANAG: VEST > pouch -> BACK`.

> **Remarque** — **Fix Overflow** règle les rangements trop pleins, pas un personnage trop lourd : déplacer des objets ne change pas le poids total. Quand le total dépasse la limite du personnage, la console le signale : il faut retirer des objets.

## Résumé

La section **Summary** affiche le poids et le remplissage du loadout, mis à jour par chaque bouton :

```
TOTAL  ·  22.9 / 80.0 kg
PARTS  ·  worn 10.8, weapons 3.9, equip. 1.6, inv. 6.6 kg
VEST  ·  Vest_ALICE_rifleman
  └ 2.0 + 2.5 kg  ·  volume 26 %
```

- la première ligne compare le poids total à la limite de l'inventaire du personnage ; `❗ ... OVERWEIGHT +4.0 kg` quand elle est dépassée ;
- puis deux lignes par équipement porté qui a de la place de rangement : l'équipement et son prefab, puis son propre poids + le poids de ce qu'il porte, et son remplissage (volume, ou emplacements pour les pochettes à emplacements). `❗` signale un équipement dont un conteneur est en alerte ;
- une dernière ligne compte les conteneurs en alerte, détaillés dans **Inventory**.

Les pochettes accrochées à un équipement comptent dans le poids de cet équipement, pas à part. Après une modification à la main dans le panneau (quantités, prefabs), cliquez sur **Refresh Containers** pour mettre le résumé à jour.

## Gérer les chargeurs

Cliquez sur **Manage Magazines**. Une boîte de dialogue demande le nombre de chargeurs de rechange voulu pour chaque arme. Ses champs s'ouvrent avec les chargeurs de rechange portés en ce moment :

| Champ | Armes | S'ouvre avec |
|---|---|---|
| **Primary** | arme principale (emplacement d'arme 0) | ses chargeurs de rechange dans l'inventaire |
| **Handgun** | arme de poing (emplacement secondaire) | ses chargeurs de rechange dans l'inventaire |
| **Others** | autres armes, lance-roquettes par exemple (roquettes) | le plus grand nombre porté pour une de ces armes |

Au-dessus des champs, la boîte nomme l'arme de chaque champ, par exemple `Primary: Rifle_M16A2  ·  3 spare magazines`. Un champ sans arme affiche `no weapon`, une arme sans chargeur (lance-roquettes à un coup) `takes no magazine`. Un chargeur compte s'il va dans l'arme (même puits de chargeur) ; celui qui est engagé dans l'arme ne compte pas.

Changez un nombre, puis cliquez sur **OK**. Un nombre tapé au clavier n'est pris en compte qu'en quittant le champ : appuyez sur **Tab** ou cliquez dans un autre champ avant **OK**. Sinon, le Workbench garde le nombre d'ouverture et la console indique qu'aucun nombre n'a changé.

- **augmenté** : l'outil ajoute les chargeurs qui manquent, avec **le chargeur engagé dans l'arme**. Avec 3 chargeurs portés et le champ passé à 6, 3 sont ajoutés. Ils sont rangés comme avec **Distribute Items** (pochettes à chargeurs d'abord).
- **baissé** : l'outil retire les chargeurs en trop qui vont dans l'arme, en commençant par le dernier conteneur du panneau, et dans chaque conteneur par ses derniers objets. Avec 6 chargeurs portés et le champ passé à 4, 2 sont retirés.
- **laissé tel qu'il s'est ouvert** : rien ne change, même pour une arme de **Others** qui porte un autre nombre que celui du champ.

La console liste ce qui a été ajouté ou retiré ; cliquez sur **Apply** pour l'écrire dans le prefab. Une arme sans chargeur par défaut est signalée dans la console : choisissez ses chargeurs dans le catalogue (vue **MAGAZINES**).

## Catalogue

La section **Catalog** liste, comme un arsenal, les prefabs des mods chargés qui conviennent aux slots du personnage chargé :

| Vue | Liste | Convient quand |
|---|---|---|
| **WORN** | les vêtements, pour chaque slot de tenue | même zone du corps que le slot (gilet pour `VEST`, casque pour `HAT`…) |
| **WEAPONS** | les armes et grenades, pour chaque emplacement d'arme | même type d'emplacement (principal, secondaire, grenade) |
| **EQUIPMENT** | les objets de chaque emplacement d'équipement | type d'objet accepté par l'emplacement (jumelles, montre) |
| **MAGAZINES** | les chargeurs, pour chaque arme du panneau | même puits de chargeur que l'arme ; celui engagé dans l'arme est marqué `loaded in the weapon` |
| **ITEMS** | tous les autres objets (soins, radios, outils…) | toujours |

1. Choisissez la vue dans **Catalog View**, et tapez si besoin des mots dans **Catalog Filter** (par exemple `alice`, `m16 tracer`) : seuls les prefabs dont le chemin contient tous les mots sont listés.
2. Cliquez sur **Search Catalog**. La première recherche parcourt les mods (de quelques secondes à une minute avec de gros mods), puis ce parcours est gardé jusqu'à la fermeture du Workbench. Les résultats indiquent le slot, le prefab et son poids ; le prefab actuel d'un slot est marqué `current`. 150 résultats au plus sont listés : la console donne le total, ajoutez des mots au filtre pour le réduire.
3. Cochez **Use** sur les résultats voulus (un `✔` apparaît dans le titre), et réglez **Count** pour les chargeurs et les objets.
4. Cliquez sur **Use Picked** :
   - les vêtements, armes et équipements remplacent celui de leur slot. Quand un vêtement est remplacé, les objets qu'il contenait sont rangés dans le nouveau, comme avec **Refresh Containers** suivi de **Distribute Items** ;
   - les chargeurs et objets sont ajoutés à l'inventaire, comme avec **Distribute Items**.

Vérifiez le résultat, puis cliquez sur **Apply**.

**Catalog Folders** fixe les dossiers parcourus dans chaque mod (par défaut `Prefabs/Characters,Prefabs/Weapons,Prefabs/Items`). Cochez **Catalog Rescan** pour parcourir à nouveau les mods à la prochaine recherche, après avoir chargé un mod ou créé des prefabs. Les personnages ne sont pas listés, ni les prefabs de base et d'aperçu, reconnus à leur seul nom de fichier (terminé par `_base`, ou contenant `preview`) : un prefab de base nommé autrement est listé. Quand **Use Picked** remplace une arme, les chargeurs de l'ancienne restent dans l'inventaire : la console liste ceux qui ne vont pas dans la nouvelle.

## Copier un loadout sur d'autres prefabs

La section **Copy** écrit le loadout du panneau dans d'autres prefabs de personnage, par exemple pour donner le même équipement à tous les fusiliers d'une mission.

1. Ajoutez les prefabs cibles dans **Copy Targets** (bouton **+**). Ils doivent être modifiables, comme le prefab chargé.
2. Cochez les parties à copier : **Copy Worn**, **Copy Weapons**, **Copy Equipment**, **Copy Inventory**.
3. Cliquez sur **Copy To Targets**, vérifiez la liste dans la confirmation, puis **Copy**.

Comment chaque partie est copiée :

- tenue, armes et équipements : slot par slot, d'après le nom du slot. Un slot que la cible n'a pas est signalé dans la console ;
- inventaire : l'inventaire de la cible est remplacé par celui du panneau, conteneur par conteneur. Les objets dont la pochette n'est pas sur l'équipement de la cible sont rangés à nouveau, comme avec **Distribute Items**, même si la cible garde une entrée vers cette pochette (laissée par un équipement qu'elle ne porte plus, souvent héritée) : cette entrée reste vide ;
- sans **Copy Inventory**, les cibles gardent leurs objets ; ceux dont le rangement disparaît avec le nouvel équipement y sont rangés.

Le panneau est copié **tel qu'il est affiché**, avec ses modifications pas encore appliquées : cliquez aussi sur **Apply** pour les écrire dans le prefab chargé. Les prefabs qui héritent d'une cible (prefabs enfants, comme les rôles faits à partir d'un soldat de base) changent avec elle, sauf s'ils définissent leur propre loadout : la confirmation le rappelle. Les cibles qui ont déjà ce loadout ne sont pas modifiées, et la console les liste à part. Toute la copie s'annule en un seul **Ctrl+Z**. Comme avec **Apply**, l'outil propose ensuite de sauvegarder le monde.

## Boutons

| Bouton | Rôle |
|---|---|
| **Load** | Charge le prefab choisi dans **Character**. Annule aussi toutes les modifications non appliquées. |
| **Refresh Containers** | Adapte l'inventaire après un changement de tenue. |
| **Clear Inventory** | Vide tout l'inventaire du panneau, après confirmation. |
| **Distribute Items** | Répartit les objets de **Items To Distribute** dans l'équipement. |
| **Fix Overflow** | Déplace les objets des rangements au-delà de leurs limites vers ceux qui ont de la place ; ceux qui ne tiennent nulle part vont dans **Items To Distribute**. |
| **Manage Magazines** | Affiche les chargeurs de rechange de chaque arme et demande le nombre voulu, puis ajoute ceux qui manquent ou retire ceux en trop. |
| **Apply** | Applique les modifications au prefab, puis propose de sauvegarder le monde. |
| **Search Catalog** | Liste les prefabs qui conviennent au personnage pour la vue choisie. |
| **Use Picked** | Met sur le loadout les résultats cochés du catalogue. |
| **Copy To Targets** | Écrit le loadout du panneau dans les prefabs de **Copy Targets**. |

## Sécurités

L'outil refuse ou demande confirmation dans les cas suivants :

- **Prefab en lecture seule** (jeu de base ou mod compilé) : Apply affiche une erreur et n'écrit rien.
- **Prefab introuvable** : si des prefabs du loadout ne peuvent pas être chargés, la console les liste au Load. Soit leur mod n'est pas chargé (RHS par exemple), soit la référence est cassée (fichier supprimé ou renommé dans un mod, y compris dans le prefab parent). Tant qu'un **vêtement porté** est introuvable, **Apply est bloqué** : ses rangements ne peuvent pas être lus. Chargez le mod, ou remplacez ce vêtement dans le panneau. Une arme, un équipement ou un objet d'inventaire introuvable ne bloque pas : Apply le réécrit tel quel et le signale dans la console. Remplacez-le dans le panneau si sa référence est cassée.
- **Écriture inhabituelle** : si Apply ferait perdre plus de la moitié de l'inventaire, vider plusieurs slots de tenue ou mettre le même objet dans plusieurs slots, une confirmation est demandée (**Cancel** par défaut).
- **Prefab modifié ailleurs** : si le prefab a changé depuis le Load (modifié à la main par exemple), Apply refuse d'écrire ; faites **Load** et recommencez.
- **Lignes ajoutées ou supprimées** dans **Worn**, **Weapons**, **Equipment** ou **Inventory** : tous les boutons sauf **Load** refusent d'agir, et une fenêtre explique quoi faire au premier refus (voir les [questions fréquentes](#questions-fréquentes)).
- **Copie** : les cibles en lecture seule, le prefab chargé lui-même et les cibles qui gardent un vêtement introuvable sont ignorés et listés dans la console ; les autres sont quand même écrits. La copie est refusée en mode Edit Prefab : ouvrez un monde.

Tous les messages de l'outil dans la console commencent par `[GDC LoadoutEditor]`.

## Questions fréquentes

**Rien ne se passe quand je choisis un prefab.**
Cliquez sur **Load** : le Workbench ne prévient pas l'outil quand le champ change.

**Le Copy/Paste du clic droit ne fonctionne pas pour coller des objets.**
C'est une limite du Workbench : **Paste** est désactivé dans le panneau des outils. Saisissez les objets à la main, ou utilisez la répartition automatique.

**J'ai ajouté ou retiré un sac, et plus aucun bouton ne répond sauf Load.**
Le sac a été ajouté par une nouvelle ligne (bouton **+**), ou retiré en supprimant sa ligne. Chaque ligne de **Worn**, **Weapons**, **Equipment** et **Inventory** correspond à un slot ou à un rangement du prefab : quand on en ajoute ou en supprime, l'outil ne sait plus où écrire et refuse tout, sauf **Load**. Une fenêtre l'explique au premier refus, la console ensuite.
Cliquez sur **Load** pour rétablir le panneau (les changements pas encore appliqués sont perdus), puis :
- pour ajouter un sac, choisissez-le dans la ligne `BACK`, vide quand le personnage n'en a pas ;
- pour l'enlever, videz le prefab de cette ligne ;
- cliquez ensuite sur **Refresh Containers** : l'inventaire gagne ou perd les conteneurs du sac.

Il en va de même pour les autres vêtements, les armes et les équipements. Pour ajouter des objets, utilisez les **Items** d'un conteneur ou **Items To Distribute**.

**J'ai appliqué mais mon fichier n'a pas changé.**
L'outil modifie le prefab en mémoire : sauvegardez le monde (**Save world** dans la fenêtre proposée, ou Ctrl+S).

**Une pochette affiche `0 / 0`, ou un gilet `NOT SPAWNED: HOLDS NOTHING ITSELF`.**
Certains équipements n'ont aucune place de rangement à eux : un gilet pare-balles seul, ou un gilet qui ne fait que porter ses pochettes (ceinturon ALICE, gilets RHS). Tout objet placé dedans ne sera pas créé en jeu. Cliquez sur **Fix Overflow** pour le ranger ailleurs.

**Le jeu montre moins de rangements que l'éditeur, et des objets du gilet ont disparu.**
L'inventaire du jeu regroupe un gilet et ses pochettes en un seul rangement : c'est normal. Les objets disparus visaient probablement le gilet lui-même, qui ne contient rien (les versions précédentes de l'outil le proposaient comme rangement). Faites **Load** : leur conteneur porte l'alerte `NOT SPAWNED: HOLDS NOTHING ITSELF`. Cliquez sur **Fix Overflow**, puis **Apply**.

**Des objets restent en `NOT ON CURRENT GEAR` après un Load.**
Le prefab vise des pochettes qui ne sont pas sur l'équipement actuel. Cliquez sur **Refresh Containers** : les objets sont rattachés à une pochette équivalente, ou déplacés dans **Items To Distribute**.

Cas particulier : le prefab vise un rangement par un ancien chemin de fichier, parce que son mod a déplacé le fichier (par exemple `Prefabs/Characters/Rhodesia/Backpacks/Pattern69_Medium_Pack_Green.et` dans Project Dingo, alors que le sac porté est dans `Prefabs/Characters/Backpacks/P69_MediumPack/`). La console l'indique au Load. **Refresh Containers** remet alors les objets dans le rangement porté qui a le même nom de fichier, et **Apply** écrit le bon chemin.

**Apply refuse d'écrire : des prefabs ne peuvent pas être chargés.**
Seul un vêtement porté introuvable bloque. Chargez le mod qui le fournit et refaites **Load**, ou remplacez le vêtement dans le panneau. Si aucun mod ne fournit le prefab (référence cassée dans un mod, comme `FieldDressing_RSF` dans Project Dingo), remplacez-le dans le panneau : un objet d'inventaire introuvable ne bloque pas Apply, mais il ne sera pas créé en jeu.
