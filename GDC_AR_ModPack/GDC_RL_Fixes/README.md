# GDC RL Fixes

Correctifs du Reforger Lobby d'origine (RL), en attendant leur correction par ses auteurs.

À charger avec RL partout où RL est chargé :

- dans le Workbench (« Open with Addons ») ;
- dans la liste des mods du serveur et l'`addons.json` de chaque mission RL, avec RL et PSCore, **avant GDC AR Lib** (qui amène TILW).

## Correctifs

- **Groupes jouables dans le World Editor** ([issue RL #78](https://github.com/JiraF4/PlayableSelector/issues/78)) : sans ce mod, ouvrir une mission dont un groupe a « Set all characters playable » coché affiche une erreur « NULL pointer », et les soldats du groupe n'apparaissent pas dans l'éditeur. Le fichier de la mission n'est pas modifié.

- **Fonctions de lobby de TILW** : TILW ne compile son code pour RL (tickets de réapparition, réapparition des morts, suppression des places non prises, marqueurs du lobby par faction) que si `PS_LOBBY` est défini, ce que seul Reforger Lobby Community fait. Ce mod le définit. TILW doit être compilé après lui : c'est le cas quand GDC AR Lib est listé après ce mod. Sinon, le log du serveur l'indique (« GDC RL Fixes | TILW was compiled before Reforger Lobby »), et seules ces fonctions manquent : équipages, générateurs et relance au début de la partie restent assurés par GDC AR Lib. Pour les tickets TILW, la faction doit être déclarée dans le mode de jeu (*Faction Respawn Count*, 0 ticket au départ) : TILW ne garde pas les tickets d'une faction absente de cette liste.

- **Interface en russe** : au démarrage d'une partie, RL passe en russe la langue de la machine qui héberge la partie, pour écrire ses statistiques, et ne remet pas la langue d'origine. Dans le Workbench ou chez un joueur qui héberge, toute l'interface (lobby, briefing) passe alors en russe ; sur un serveur dédié, seul le serveur change de langue. Ce mod remet aussitôt la langue d'origine. Le fichier de statistiques de RL (envoyé seulement si le serveur a un `StatSender_Config.json`, ce qui n'est pas le cas chez GDC) n'est plus écrit en russe.

Quand RL aura corrigé un défaut, retirer son correctif ; quand il n'en reste aucun, ne plus charger ce mod.

## Licence

Arma Public License Share Alike (APL-SA), © 2025-2026 tanin69 / Grèce de canards. Détail et exceptions : [LICENSING.md](../../LICENSING.md).
