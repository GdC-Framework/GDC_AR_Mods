# _Media : sources des images

Ce dossier contient les images sources (vignettes, pages Workshop, textures custom) utilisées par les addons GDC.

Il est volontairement **en dehors des dossiers d'addons** pour ne pas être affiché dans le Workbench.
## Organisation

| Dossier | Contenu |
|---|---|
| `Thumbnails/` | Vignettes de missions (`m_sIcon`) |
| `Workshop/` | Images des pages Workshop (`thumbnail.png`, preview, galerie) |
| `Icons/` | Icônes d'outils Workbench, gardées en archive : un outil publié ne peut afficher qu'une icône FontAwesome (`awesomeFontCode`) |
| `Textures/` | Sources des textures custom (affiches, panneaux, etc.) |
| `Docs/` | Sources des documents pour les joueurs (aide-mémoire, etc.), à exporter vers le wiki |
| `Shootings/` | Séances de captures en jeu, **hors git** (trop lourd pour LFS). Un dossier `AAAA-MM-JJ_sujet/` par séance : `rafales/` (prises brutes pleine résolution, jamais retouchées), `selection/` (planches contact, prises proposées), `scene.md` (de quoi rejouer la séance : monde, entités, caméra, heure, météo, réglages, choix retenus). Les images finies et recadrées vont dans leur dossier de destination |
| `Wiki_media/` | Images envoyées sur le wiki GDC, **hors git** |

Les dossiers `_Originaux/` peuvent être ajoutés dans chaque catégorie si besoin.

Pas d'accents ni de caractères spéciaux dans les noms de fichiers et de dossiers (Workbench ignore les dossiers dont le nom contient des caractères non ASCII).

Les écrans de chargement des missions, leur outil et leur mode d'emploi sont partis avec les missions, dans le dépôt de leur auteur.

## Git LFS

Les images de ce dossier (`png`, `jpg`, `psd`, `xcf`, `kra`, `tif`) sont stockées avec **Git LFS** (voir `.gitattributes` à la racine du dépôt). Pour les récupérer, chaque contributeur doit installer Git LFS une fois :

```
git lfs install
```

Le quota LFS gratuit de GitHub est limité (stockage et bande passante) : éviter d'y versionner des fichiers inutilement lourds (vidéos, captures en 4K multiples).
