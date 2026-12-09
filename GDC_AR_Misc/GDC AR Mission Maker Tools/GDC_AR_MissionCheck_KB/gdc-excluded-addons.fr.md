# Addon déconseillé chargé (GDC)

[English](gdc-excluded-addons.md) | Français

Règle 2.4 · avertissement · convention GDC

## Ce qui se passe
Certains addons posent ou peuvent poser problème dans les missions GDC. S'il est chargé dans le Workbench, la mission risque d'en dépendre, et le serveur et les joueurs le chargent alors aussi.

## Addons déconseillés
| Addon | Signalé | Pourquoi |
|---|---|---|
| Anarchy Map Markers & Drawings (69A510CE600D1126) | dans les missions Reforger Lobby | possible incompatibilité avec Reforger Lobby : les deux modifient les marqueurs de la carte (`SCR_MapMarkersUI`) et son menu radial ; pas encore vérifié en jeu |

La liste est dans le catalogue des règles (`GDC_MMCheckCatalog.GetExcludedAddons`) : tenez les deux à jour ensemble.

## Que faire
Retirez l'addon des dépendances de l'addon de la mission, et de la liste des mods du serveur.

## Quand retirer un addon de la liste
Quand le jeu montre qu'il n'y a pas de conflit, ou qu'il est corrigé par l'addon ou par Reforger Lobby.

## Historique
- 18/11/2026 : Anarchy Map Markers & Drawings déjà exclu des configs serveur des missions Reforger Lobby.
- 21/11/2026 : règle écrite.
- 03/12/2026 : Anarchy Map Markers & Drawings retiré de la liste : GDC ne l'utilise plus du tout, jusqu'à nouvel ordre.
- 09/12/2026 : Anarchy Map Markers & Drawings remis, en avertissement (un MM peut l'ajouter à la main) ; la règle devient un avertissement.
