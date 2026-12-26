# Publier un mod sur le Workshop

`publish_mod.py` publie une mise à jour d'un mod GDC en ligne de commande, en deux étapes séparées : `prepare` empaquette sans rien envoyer, `send` envoie.

## Avant de commencer

- Le mod a déjà une page sur le Workshop : la première publication se fait à la main, dans le Workbench.
- Le Workbench est fermé, et il a déjà servi à publier sur ce PC : le script utilise la connexion Bohemia enregistrée dans son profil. Il ne demande et ne stocke aucun mot de passe.
- Les modifications à publier sont commitées et poussées. **Le script empaquette le dernier commit**, jamais les fichiers de travail, sauf la miniature `thumbnail.png` quand Git l'ignore.
- Les dépôts des mods GDC sont clonés à côté de celui-ci : le script cherche les mods dans tous. La liste est dans `REPOS`, au début du script.
- Les notes de version sont dans le `CHANGELOG.md` du dépôt du mod, sous le titre du mod : `### 2.10.0 - not published`, puis la liste. Pour un mod qui n'y est pas suivi (GDC Missions), les écrire dans un fichier et le donner avec `--notes`.

## Commandes

À lancer depuis la racine du dépôt, avec le Python de gdc-enfusion-mcp :

```
set PY=C:\Dev\Enfusion\gdc-enfusion-mcp\.venv\Scripts\python.exe

%PY% Tools\Publish\publish_mod.py list
%PY% Tools\Publish\publish_mod.py prepare "GDC Core" 2.10.0
%PY% Tools\Publish\publish_mod.py send "GDC Core" 2.10.0 --confirm "GDC Core 2.10.0"
```

- **`list`** : les mods des dépôts GDC et leur version en ligne.
- **`prepare`** : vérifie que la version est plus récente que celle du Workshop, empaquette une copie propre du dernier commit, puis affiche ce qui partira : fichiers ajoutés, retirés et modifiés par rapport à la copie téléchargée sur ce PC, modifications non commitées laissées de côté, notes de version. S'arrête à la première erreur de script.
- **`send`** : envoie le paquet préparé, attend que la page du Workshop affiche la nouvelle version, puis date l'entrée de `CHANGELOG.md` (à commiter). Refuse si le paquet a changé, si le mod a de nouveaux commits, si le commit n'est pas poussé ou sans `--confirm`.

Quand plusieurs mods vont ensemble, publier d'abord ceux dont les autres dépendent : GDC Core, GDC Equipment, puis GDC Missions.

## À savoir

- Une version publiée ne se remplace pas : pour corriger, il faut publier une version suivante.
- Nom, description, images et visibilité sont repris de la publication précédente. Pour les changer, passer par la fenêtre *Publish Project* du Workbench.
- Le Workbench répond toujours « réussi », même après un échec : le script se fie à son journal et à la page du Workshop. S'il affiche `NOT CONFIRMED`, regarder la page avant de recommencer.
- Le Workbench empaquette le **dernier** mod chargé. Quand un mod a besoin d'autres mods absents de son `addon.gproj` pour compiler, ils sont listés dans `publish.json` et le script charge le mod à publier en dernier. Il vérifie ensuite que le paquet est bien celui du mod demandé.
- Les paquets préparés sont dans `%LOCALAPPDATA%\GDC\publish`, un dossier par mod, remplacé à chaque `prepare`.
