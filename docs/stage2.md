# Étape 2 — validation passive

Validation passive courte terminée, sans émission eBUS. Les tests d'endurance 30 min/24 h sont retirés des prérequis.

## Hors bus — 15 décembre 2026

- Démarrage après OTA et API chiffrée vérifiés ; hostname et clé conservés.
- `allow_active_reads: false` : même une demande de session ne peut autoriser d'émission.
  Test du composant réel avec transport simulé ajouté et réussi ; transport amont inchangé.
- Paramètres relus dans le pilote UART : 2400 bauds, 8 bits (enum 3), aucune parité (0),
  un stop (1). RX GPIO14 / TX GPIO15 concordent avec le brochage officiel du Stick :
  https://adapter.ebusd.eu/v5-c6/stick.en .
- TX/RX inversés configurés et source ESPHome/amont inspectée. Repos TX bas attendu
  suivant l'interface utilisée par le transport amont, lu à 0 sur cinq échantillons de GPIO15.
  L'observation active seulement l'entrée numérique du pad, sans changer sa sortie UART.
- Capture hors bus : aucun événement TX, aucune transaction, aucune trame ou réponse,
  aucun CRC ni débordement signalé. Un octet RX isolé au démarrage, non interprété.
- Ce sont des contrôles logiciels et des lectures numériques du pad. Ni tension analogique,
  ni transitoires de boot, ni étage isolé côté eBUS mesurés. Schéma électrique complet du
  Stick non identifié ; ne pas assimiler le tableau officiel des broches à ce schéma.
- Aucune incompatibilité concrète observée justifiant une mesure physique supplémentaire
  comme prérequis. Reconnexion demandée pour un essai strictement passif court.

Capture privée : `captures/raw/stage2-disconnected.jsonl`. Les réglages bruts sont dans
les événements `hardware` : baud sur quatre octets LE, enums bits/parité/stop, niveau TX.


## Après reconnexion — capture passive de 45 secondes

Capture privée : `captures/raw/stage2-connected-01.jsonl`, SHA-256
`69f7e368f6931219bfc2169ee0bb1e9cc809403520bfec1d2cab646a270d6cdb`.
Analyse détaillée privée : `.esphome/stage2-analysis.json`. Le rejeu est reproductible
avec `uv run --locked bridgenet replay captures/raw/stage2-connected-01.jsonl`
sur le poste conservant la capture privée. Les paquets bruts ne sont pas inclus dans le dépôt.

- 1 599 octets UART dans 54 blocs RX, zéro bloc TX ; 11 trames décodées par le hub.
- Rejeu hors ligne : les 11 télégrammes sont CRC-valides, mêmes sources, destinations,
  commandes et données que les 11 callbacks du firmware ; aucune divergence, aucun reste tronqué.
- Deux séquences d'échappement `a9 01` observées et correctement rejouées en octet logique `aa`.
- 69 événements firmware, séquences 334 à 402 consécutives ; aucun marqueur de perte.
  La seule déconnexion est la fermeture volontaire du collecteur à la fin de la capture.
- Quatre relevés de statistiques : `passive=true`, `busy=false`, `wedged=false`,
  succès/échecs/arbitrages perdus/CRC/débordements tous à zéro. Un seul identifiant de boot.
- Heap libre : 295 988 octets aux quatre relevés ; minimum depuis boot 285 988 ;
  plus grand bloc 278 528. Aucune dérive visible sur cet essai court.
- Entre le premier et le dernier relevé : compteur RX +1 078, compteurs de trames +7.
  Les blocs UART horodatés dans cette même fenêtre totalisent 1 074 octets :
  les frontières ne sont pas un instantané atomique (regroupement UART jusqu'à 32 octets,
  délai de 20 ms, file d'export). Cet écart de fenêtre de 4 octets ne constitue pas un
  trou de séquence et ne permet pas de conclure à une perte d'octets. Ne pas présenter
  la comparaison de ces fenêtres comme une preuve d'exhaustivité électrique.

### Concordance avec le référentiel local

Toutes les trames de cette fenêtre proviennent de `77`, destination broadcast `fe`, PBSB `2010`.

| Occurrences | Registre | Comparaison au CSV Aquanext |
|---|---|---|
| 9 | `d69a` | correspond à `dhw.current_heating_mode` : champ `SIN` initial = 1, mode BCD = 0 (`off`). Octets ignorés conservés dans la capture privée. Aucune réinterprétation du décodage local. |
| 2 | `da46` | correspond à la piste commentée `fe2010_da46` ; données conservées dans la capture privée, sans inventer de signification. |

Le prototype valide ici le transport et la conservation des données ; le décodage métier
ci-dessus est une analyse hors ligne suivant le CSV, pas encore des entités ESPHome.
Aucun échange unicast ou réponse esclave observé pendant cette capture. Les températures,
consignes, horloge et vacances n'ont pas été observées dans cette fenêtre ; elles ne sont
ni invalidées ni considérées couvertes par cet essai. Aucun résultat de lecture active
ou de parité complète n'est revendiqué.

## Conclusion et limites

Réception BridgeNet, cadrage/CRC, échappement, export brut Mac et rejeu cohérents sur cet
échantillon ; aucune perte détectée au niveau des événements instrumentés, aucun crash
ni instabilité mémoire observés. Cela ne remplace ni une mesure analogique ni une preuve
contre toute perte silencieuse au niveau physique/UART, et ne constitue pas un test d'endurance.
Aucun obstacle identifié nécessitant de modifier le transport amont.

Étape 3 non commencée. Le firmware conserve `allow_active_reads: false` ; son activation
nécessitera une nouvelle configuration/OTA après validation explicite de la suite.
