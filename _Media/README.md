# _Media : sources des images

Ce dossier contient les images sources (loading screens, vignettes, pages Workshop, textures custom) utilisées par les addons GDC.

Il est volontairement **en dehors des dossiers d'addons** pour ne pas être affiché dans le Workbench.
## Organisation

| Dossier | Contenu |
|---|---|
| `LoadingScreens/_Originaux/` | Sources pleine résolution : captures, photos, fichiers PSD/XCF/KRA. **Jamais modifiés par les outils** |
| `LoadingScreens/Exports/` | Exports recadrés 16:9 et redimensionnés en 1280 × 720, générés par le script, prêts à importer (`m_sLoadingScreen`) |
| `Tools/` | Outils de préparation des images |
| `Thumbnails/` | Vignettes de missions (`m_sIcon`) |
| `Workshop/` | Images des pages Workshop (`thumbnail.png`, preview, galerie) |
| `Icons/` | Icônes d'outils Workbench, gardées en archive : un outil publié ne peut afficher qu'une icône FontAwesome (`awesomeFontCode`) |
| `Textures/` | Sources des textures custom (affiches, panneaux, etc.) |
| `Docs/` | Sources des documents pour les joueurs (aide-mémoire, etc.), à exporter vers le wiki |
| `Shootings/` | Séances de captures en jeu, **hors git** (trop lourd pour LFS). Un dossier `AAAA-MM-JJ_sujet/` par séance : `rafales/` (prises brutes pleine résolution, jamais retouchées), `selection/` (planches contact, prises proposées), `scene.md` (de quoi rejouer la séance : monde, entités, caméra, heure, météo, réglages, choix retenus). Les images finies et recadrées vont dans leur dossier de destination |
| `Wiki_media/` | Images envoyées sur le wiki GDC, **hors git** |

Les dossiers `_Originaux/` peuvent être ajoutés dans chaque catégorie si besoin.

## Convention de nommage

Un export porte **le même nom que le `.edds` qu'il produit** dans l'addon :

```
_Media/LoadingScreens/_Originaux/huey_1.png
  → _Media/LoadingScreens/Exports/huey_1.png
  → GDC_AR_Missions/GDC_Missions/UI/MissionLoadingScreens/huey_1.edds
```

Pas d'accents ni de caractères spéciaux dans les noms de fichiers et de dossiers (Workbench ignore les dossiers dont le nom contient des caractères non ASCII).

## Loading screens : règles

- **Format 16:9**, chaque côté **multiple de 4** (sinon pas de compression GPU, fichier 3 à 4 fois plus lourd).
- Taille recommandée : **1280 × 720** ; 1920 × 1080 au maximum.
- PNG **RVB sans couche alpha**.
- Les loading screens vont dans **l'addon de missions du MM** : chez tanin69, GDC Missions. Un écran partagé par plusieurs missions va dans `UI/MissionLoadingScreens/` à la racine de l'addon, un écran propre à une mission dans le dossier de la mission (`worlds/<auteur>/<mission>/UI/`). Plus aucun écran de mission dans GDC Core.

Ordre de grandeur attendu : environ 0,9 Mo par `.edds` en 1280 × 720 sans mipmaps.

## Procédure (loading screens)

1. Placer l'original dans `LoadingScreens/_Originaux/`, avec son nom définitif (sans accent ni espace).
2. Double-cliquer sur `Tools/Preparer_LoadingScreens.cmd` : les originaux nouveaux ou modifiés sont recadrés au centre en 16:9 et exportés en 1280 × 720 dans `LoadingScreens/Exports/`. Pour un autre cadrage que le centre, déposer dans `_Originaux/` une version déjà recadrée en 16:9.
3. Copier l'export dans l'addon de missions (par exemple `GDC_AR_Missions/GDC_Missions/UI/MissionLoadingScreens/`), puis l'importer dans Workbench (projet de cet addon ouvert depuis le dépôt Git), sans mipmaps. Le PNG copié reste à côté du `.edds` : c'est sa source pour Workbench, et la publication d'une mission le copie dans le bundle quand l'image sert d'icône ou d'aperçu (`m_sIcon`, `m_sPreviewImage`). **Ne jamais le supprimer** : sans lui, le `.edds` est effacé par Workbench et la publication échoue (« Cannot copy image »). Il est versionné via LFS. Une image déjà importée garde son GUID : les missions qui la référencent restent valides.
4. Référencer le `.edds` dans le `.conf` de la mission (`m_sLoadingScreen`, `m_sPreviewImage`…).
5. Committer l'original et l'export dans `_Media/` en même temps que le `.edds`, son `.meta` et le PNG de l'addon.

Le script nécessite Python ; le `.cmd` installe Pillow au premier lancement si besoin.

## Git LFS

Les images de ce dossier (`png`, `jpg`, `psd`, `xcf`, `kra`, `tif`) sont stockées avec **Git LFS** (voir `.gitattributes` à la racine du dépôt). Pour les récupérer, chaque contributeur doit installer Git LFS une fois :

```
git lfs install
```

Le quota LFS gratuit de GitHub est limité (stockage et bande passante) : éviter d'y versionner des fichiers inutilement lourds (vidéos, captures en 4K multiples).
