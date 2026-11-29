# Purée de poix : protocole de test

Trois niveaux, du plus automatique au plus humain. On ne passe au suivant que si le précédent est vert.

| Niveau | Quoi | Durée | Qui |
|---|---|---|---|
| 0 | Compilation et contrôle de la mission | 5 min | tanin, seul |
| 1 | Test automatique sur serveur dédié local, 2 clients | ~40 min | personne (la machine joue) |
| 2 | Contrôle visuel sur serveur dédié local | ~45 min | tanin, 1 ou 2 fenêtres |
| 3 | Session réelle sur le serveur GDC, mods publiés | 1 h 30 | 8 à 14 joueurs + 1 GM |

## Niveau 0 : avant tout test

Le Workbench doit être fermé pour les commandes en ligne.

1. `powershell -ExecutionPolicy Bypass -File Tools/MissionTests/run_mission_test.ps1 -Compile` : « COMPILED », sinon corriger.
2. Dans le Workbench, menu GDC > Check Mission sur `Puree_de_poix.ent` : aucune erreur.
3. Vérifier qu'il ne reste aucun délai de test dans les layers :
   - `systems.layer`, événement `PDP_PlayersOnSite` : renforts et `PDP_HELI` à 420 s ;
   - `ia/opfor.layer`, `PDP_WakeTrigger` : 60-90, 90, 30 et 300 s ;
   - `systems.layer`, événement `PDP_FogLiftAt7` : `PDP_FOG_LIFT` à 2880 s (7h00) ;
   - `build/ambiance.layer`, `PDP_FogLiftTrigger` : `m_fDuration 900` ;
   - `PDP_RdmBTR_Layer` en `ON_TRIGGER_ACTIVATION`.

## Niveau 1 : test automatique

```powershell
powershell -ExecutionPolicy Bypass -File Tools/MissionTests/run_mission_test.ps1 -Mission PDP
```

Deux fenêtres de jeu s'ouvrent : ne pas y toucher. Le client 1 prend le Pilot (aSokol), le client 2 le TL de Voron. Les délais de la mission sont les vrais. Le bilan donne une ligne PASS, FAIL ou WARN par contrôle, puis les erreurs des 3 logs.

Ce que le test vérifie :

- **Lobby**
  - 14 slots, rôles des 3 groupes ;
  - équipement commun et par rôle (radios R-148 du SL, du Medic et des TL ; sac et soins du Medic ; PKM, PK, RPG-7, PM…) ;
  - une caisse de ravitaillement et une de documents, chacune sur un seul des 4 points, avec son parachute et son contenu exact ;
  - 23 IA ennemies au départ, renforts, vagues, BTR aléatoires et hélico absents ;
  - aucun drapeau de mission levé.
- **Départ**
  - blessures : pilote touché à 3 endroits, TL à 1 endroit, jamais aux jambes, un seul saignement ;
  - radio du TL réglée sur 31000, pas de radio pour le pilote.
- **Site du crash**
  - drapeau `PDP_PLAYERS_ON_SITE` dès l'entrée dans la zone de recherche ;
  - les tirs du crash ne réveillent pas la base ;
  - renforts et `PDP_HELI` 420 s plus tard : équipage du BTR1 (3), escouade Rfl1 (6) ;
  - 3 BTR aléatoires sur 6, chacun avec 3 hommes, phares éteints ;
  - hélico d'ambiance avec son pilote.
- **Base aérienne**
  - un tir d'IA lève `PDP_BASE_ALERT`. Si aucune IA ne tire en 240 s : FAIL, puis le test force le drapeau pour vérifier la suite ;
  - vagues à +60-90 s, +90 s, +30 s et +300 s, avec 2, 5, 5 et 6 hommes ;
  - tenues A, B et C conformes (casque, 6B2, Lifchik, chargeurs) ;
  - chaque groupe a quitté son bâtiment 60 s après la dernière vague (WARN sinon : porte ou navmesh).
- **Brouillard** (délais raccourcis par le test, après avoir vérifié les vrais : 2880 s et 900 s)
  - pas de levée avant `PDP_FOG_LIFT`, levé à +60 s ;
  - horloge du jeu à vitesse réelle : les 2880 s de la mission mènent de 6h12 à 7h00 ;
  - levée depuis le brouillard Haze, environ 40 % de baisse après 50 s, brouillard à 0 après 120 s ;
  - côté clients : chaque client voit le même brouillard que le serveur, qui baisse sans remonter.
- **Hélico d'ambiance**
  - décollage, passage sur son orbite, disparition après ses tours ;
  - FPS du serveur et nombre maximal d'IA.

Le test ne couvre pas : le rendu, le son, le vol des joueurs, la difficulté, l'infiltration au couteau, les outils GM, la version publiée.

## Niveau 2 : contrôle visuel en local

Sur serveur dédié local avec les sources (procédure « RL sur dédié local » : script temporaire de passage du lobby, à supprimer ensuite et jamais commité). Une fenêtre en joueur, une en GM si possible.

| # | À regarder | Attendu |
|---|---|---|
| 1 | Briefing et carte | Sections du briefing, marqueurs « Crash », zone et étiquette « Caisses ? », point d'insertion |
| 2 | Départ (06:12) | Brouillard épais, nuit finissante, blessures ressenties (ACE : douleur, tremblement, pilote inconscient possible) |
| 3 | Épave | Feu, fumées, débris en place |
| 4 | Caisses | Parachutes visibles dans les arbres, caisses ouvrables, objets bien nommés |
| 5 | Site du crash | Patrouilles qui bougent, défenseurs à l'épave, UAZ en place |
| 6 | Renforts | BTR arrivant du nord-est sans phares, escouade à pied près de l'épave |
| 7 | Hélico d'ambiance | Visible et audible dans le brouillard, ne tire pas sur l'infanterie |
| 8 | Base, en douce | Gardes en animation ; un garde tué au couteau sans tir ne réveille personne |
| 9 | Base, au premier tir | Les soldats sortent des 3 bâtiments, sans rester coincés à l'intérieur, sans casque ou sans gilet selon le soldat |
| 10 | Mi-8 à voler | Il démarre et décolle |
| 11 | Brouillard à 7h00 | 48 min après le départ, il se lève en 15 min, sans à-coups |
| 12 | GM | Voit et déplace les caisses ; reçoit les messages de chat (renforts, hélico, brouillard) |

## Niveau 3 : session réelle

Serveur GDC, mods publiés (GDC Core avec l'état Haze, GDC Missions, REAPER AiHelicopters), `addons.json` de la mission. Un GM observe et note ; les joueurs jouent normalement.

Le GM note pour chaque phase l'heure réelle et ce qu'il voit :

| Phase | Le GM vérifie |
|---|---|
| Lobby | Tous les slots prennent, radios réglées, personne ne reste bloqué |
| Départ | 3 blessés dont le pilote, le Medic peut soigner |
| Zone de recherche | Message « reinforcements in 7 min », puis renforts et hélico à l'heure |
| Base | Réveil au premier tir, vagues à l'heure, FPS du serveur |
| 7h00 | Message GM « 7:00: the fog lifts over 15 min. », le brouillard se lève pour tous les joueurs |
| Évasion | Les pilotes sortent l'hélico |
| Fin | Fin manuelle par le CdO, photo GM |

À la fin, récupérer le `console.log` du serveur et le passer à `log_summary`.

## Avant publication

- Supprimer `debug.layer`. Fait le 29/11/2026.
- Retirer les scripts GDC_EnfusionMCP (`wb_handlers_remove`). Fait le 29/11/2026.
- Écrire l'`addons.json` de la mission, avec REAPER AiHelicopters.
- Publier GDC Core avec l'état météo Haze.
