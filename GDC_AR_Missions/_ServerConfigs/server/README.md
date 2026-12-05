# Config de référence du serveur dédié GDC

Le modèle de la config du serveur de jeu GDC est dans GDC Mission Maker Tools : `Configs/GDC MM/ServerTemplate.json`. Le plugin *Server Config* (Plugins > GDC) le recopie pour chaque mission en remplissant :

- `scenarioId` : le header de la mission ;
- `mods` : la liste des mods de la mission (règle dans `Configs/GDC MM/ServerMods.conf`).

Le fichier, `RL-<terrain>-<mission>.json`, va dans `_ServerConfigs`, à côté du dossier de l'addon de la mission, sous le chemin du monde (ex. `tanin69/Ca Flume/`).

Le reste est gardé tel quel, réglages d'ACE et de CVON compris. Le nombre de joueurs (30) n'est qu'indicatif.

`<RCON_PASSWORD>`, `<GAME_PASSWORD>` et `<ADMIN_PASSWORD>` sont à remplacer par les vrais mots de passe, qui restent sur le serveur. Le dépôt et le Workshop sont publics : ne jamais les écrire dans le modèle.

Origine : config du serveur relevée le 22/11/2026 (`mine3.json`). Noms de champs vérifiés dans le code d'ACE 1.5.40/41 et de Coalition VON 3.2.4.

## Appliquer un changement

1. Reporter le changement dans la config du serveur, puis dans le modèle de MM Tools (et dans ce fichier pour ACE et CVON). Relancer *Server Config* sur les missions.
2. Redémarrer le serveur. ACE et CVON ne lisent `missionHeader` qu'au premier chargement de mission, pas lors d'un changement de scénario.
3. Pour CVON, le log du serveur doit afficher `[CVON] Server settings from the server config's missionHeader`.

Un nom de champ mal écrit est ignoré sans message : vérifier le nom dans le code du mod.

Un bloc absent garde les réglages du mod. Pour CVON, en revanche, un champ absent du bloc reprend la valeur par défaut de CVON, pas celle de la mission : écrire les dix champs.

## Réglages ACE (`missionHeader.m_ACE_Settings`)

Seuls les réglages qui diffèrent du défaut du mod sont listés.

**ACE Finger** (`m_ACE_Finger_Settings`)

| Champ | GDC | Défaut |
|---|---|---|
| `m_fPingRangeM` (portée du ping, m) | 3 | 10 |
| `m_fMapPointingRangeM` (portée du pointage sur la carte, m) | 3 | 10 |

**ACE Medical Core** (`m_ACE_Medical_Core`)

| Champ | GDC | Défaut |
|---|---|---|
| `m_fMedicalKitHealingPerExecution` (soin par utilisation de la trousse) | 8 | 10 |
| `m_ePainScreenEffectType` (effet de douleur à l'écran) | 4 = flou radial | 1 = flash blanc |
| `m_fSecondChanceOnHead` (seconde chance sur un coup mortel à la tête) | 1 | 0 |

**ACE Medical Breathing** (`m_ACE_Medical_Breathing`) : complications respiratoires désactivées.

| Champ | GDC | Défaut |
|---|---|---|
| `m_fAirwayObstructionChance` (obstruction des voies aériennes) | 0 | 0,15 |
| `m_fVomitChancePerMinute` (vomissement) | 0 | 0,1 |
| `m_fPneumothoraxChance` (pneumothorax) | 0 | 0,51 |
| `m_fPneumothoraxDeteriorationChancePerMinute` | 0 | 0,5 |
| `m_fPneumothoraxArrestEnabled` (arrêt cardiaque par pneumothorax) | false | true |
| `m_fTensionPneumothoraxChance` (pneumothorax sous tension) | 0 | 0,15 |
| `m_fCPRPassiveVentilationRateBPM` (ventilation passive pendant la RCP) | 0,3 | 0,5 |
| `m_bPaCO2Enabled` (simulation du CO2 sanguin) | false | true |

Les autres mods ACE n'ont pas de bloc : ils gardent leurs réglages par défaut.

## Réglages CVON (`missionHeader.m_CVON_Settings`)

| Champ | GDC | Défaut |
|---|---|---|
| `m_eRadioGameAudio` (sons du jeu mêlés aux transmissions) | 1 = imposé à tous | 0 = choix du joueur |
| `m_bRadioVoicePickup` (le micro capte les voix proches de l'émetteur) | true | false |
| `m_bTerrainInterference` (le relief affaiblit le signal) | true | true |
| `m_fTerrainInterferenceStrength` | 0,5 | 0,5 |
| `m_eRadioDuplex` | 0 = half duplex | 0 |
| `m_bSquelchTones` (squelch en début et fin d'émission) | true | true |
| `m_bTransmissionCutOff` (coupure si l'émetteur tombe) | true | true |
| `m_bHandheldSpeakers` (haut-parleur des radios portatives) | true | true |
| `m_bDroppedRadiosTransmit` (une radio posée au sol diffuse) | true | true |
| `m_fAIHearing` (les IA ennemies entendent les joueurs parler) | 0,3 | 0 |
