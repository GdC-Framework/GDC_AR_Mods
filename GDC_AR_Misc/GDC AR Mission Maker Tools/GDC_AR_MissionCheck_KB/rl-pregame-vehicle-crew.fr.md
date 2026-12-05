# Véhicule TILW mobile apparu avant la partie

[English](rl-pregame-vehicle-crew.md) | Français

Règle 4.11 · avertissement · comportement d'addon

## Ce qui se passe
Un véhicule qu'un spawner TILW fait apparaître avant la partie (`m_pregameSpawn` coché), avec un équipage qui a des points de passage, ne part jamais : environ 20 s après son apparition, toujours avant la partie, son équipage descend et ne remonte jamais. Un tireur quitte aussi sa tourelle.

## Cause
Reforger Lobby refuse de démarrer un moteur tant que le gel n'est pas fini, lobby et briefing compris (`OnBeforeEngineStart`, `PS_M_VehicleControllerComponent.c`). Le pilote IA essaie de rouler vers son point de passage, échoue, et l'équipage descend.

## Preuve
Test de Davay du 05/12/2026 sous Reforger Lobby 1.6.121 : les équipages des deux patrouilles M1025 apparues avant la partie sont descendus entre +19 et +21 s, tourelles vides à la fin. Apparues au début de la partie, leurs équipages sont montés et elles ont roulé. Un équipage sans points de passage (Ural ZU-23) reste en place.

## Que faire
Décochez `m_pregameSpawn` : le véhicule et son équipage apparaissent au début de la partie. Loin des joueurs, l'équipage ne monte qu'une fois ceux-ci plus proches (IA au LOD maximal) : environ 50 s après le début sur Davay.

Un véhicule qui doit rouler pendant le gel demande plutôt `m_bEnableMoveOnFreeze` sur son contrôleur de véhicule.

## Quand retirer la règle
Quand Reforger Lobby laissera les pilotes IA démarrer leur moteur avant la partie.

## Historique
- 05/12/2026 : cause trouvée sur Davay, règle écrite (Reforger Lobby 1.6.121).
