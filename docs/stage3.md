# Étape 3 — lectures actives réelles, 15 décembre 2026

Historical stage 3 report. Stage 4 is now complete; see [stage4.md](stage4.md)
for current decoder coverage and limitations. The closure notes below describe
the state at the end of stage 3.

Les deux lectures demandées sont validées sur l'Aquanext. Aucune écriture de registre,
aucune découverte d'adresses et aucun test d'endurance. Aucun portage fonctionnel commencé.
Version du projet conservée : 0.1.0.

## Préparation et adresse source

- Fenêtre passive préalable de 20 s : source `77` observée, destination `fe`, aucune
  source `31`, compteurs d'émission/CRC/arbitrages perdus/débordements à zéro.
- `31` est une adresse initiateur eBUS valide et reste l'adresse utilisée. Une fenêtre
  passive ne prouve pas l'absence absolue d'un autre appareil silencieux à cette adresse.
  Le veto du firmware en cas de source `31` étrangère observée reste en place.
- Pendant les essais uniquement, `allow_active_reads: true` activé et déployé par OTA chiffré. Le firmware démarre toujours
  passif, sans interrogation automatique. Les 8 tests Python, les deux suites C++, la
  validation de configuration et la compilation/vérification passent. Transport amont inchangé.
- Identité MAC vérifiée par l'API chiffrée avant essai ; 6 s d'observation après connexion,
  puis session explicitement armée pour 40 s. Une seule lecture en cours, intervalle minimal 5 s.

## Résultats et corrélation

| Requête | Résultat selon le référentiel CSV | Validation |
|---|---|---|
| `2000` vers `7c`, registre `6313` | Température haute du ballon : **20,2 °C** | Réponse synchrone de `7c`, octet initial `01`, valeur `SIN` signée little-endian /10. CRC maître et réponse valides, ACK cible et ACK initiateur observés. Résultat associé à l'identifiant 3001. |
| `2001` vers `fe`, registre `6126` | Consigne normale : **55,0 °C** ; minimum annoncé **40,0 °C**, maximum annoncé **70,0 °C** | Envoi broadcast réussi puis réponse `200e` de `77` vers `fe`, registre `6126`, valeur/min/max signés little-endian /10. Un candidat associé à l'identifiant 3002. |

- Première lecture : 68 ms entre admission et résultat firmware.
- Seconde lecture : réponse `200e` décodée 63 ms après le callback `broadcast_sent`
  (58 ms après le SYN TX final, selon l'horodatage logiciel). Ce callback seul ne prouve
  pas la réponse ; celle-ci est vérifiée séparément dans le flux brut et le callback passif.
- Deux départs de requêtes espacés de 6 294 ms, conformes à l'intervalle minimal.
- Aucune autre requête `2001/6126` observée dans la capture, un seul candidat `200e/6126`
  après notre envoi. Cela établit une association expérimentale forte pour cet essai,
  sans inventer un identifiant transactionnel dans le protocole broadcast.
- Les 20,2 °C et la sémantique « température haute » suivent le décodage local ; aucune
  mesure de température indépendante effectuée. La cohérence du cadrage et du décodage
  est vérifiée, pas la calibration ou l'emplacement physique de la sonde.
- Le maximum 70 °C est la limite annoncée lors de cet essai, pas une nouvelle borne
  universelle : le nombre HA actuel autorise 75 °C. Le référentiel reste inchangé ;
  conserver cette observation pour la gestion future des limites reçues de l'appareil.

## Arbitrage et coexistence

- Deux transactions réussies ; zéro échec, zéro perte d'arbitrage, zéro erreur CRC.
  Un seul départ source `31` par requête dans TX : aucune reprise observée.
- Vérification d'écho par octet et handshake assurés par le transport amont inchangé ;
  SYN de fin capturé pour les deux transactions. Délai d'arbitrage configuré : 200 µs.
- Le résultat valide l'acquisition normale sur ce bus. Aucune collision n'a été provoquée
  pour tester une perte d'arbitrage ; les horodatages par bloc en millisecondes ne mesurent
  pas le respect des timings électriques à la microseconde.
- Six trames étrangères reçues pendant la session, dont la réponse `200e`, puis deux après
  fermeture. Les neuf callbacks passifs de toute la capture correspondent exactement aux
  neuf télégrammes étrangers retrouvés par le rejeu UART RX.
- Les deux transactions propres sont également retrouvées dans le rejeu RX, avec réponse
  unicast identique au résultat firmware. Le compteur `responses_seen=0` concerne les
  réponses passivement observées : la réponse à notre lecture est délivrée par le callback
  actif et n'est pas comptée comme réponse passive. Ce zéro ne signifie pas absence de réponse.
- En fin d'essai : session explicitement fermée, `passive=true`, `busy=false`, `wedged=false`.
  Le droit de lecture a ensuite été désactivé pour la clôture : `allow_active_reads: false`
  est la configuration par défaut conservée dans le dépôt. Aucune session ne se réarme seule.

## Capture et diagnostics

- Essai de quelques dizaines de secondes ; 11 télégrammes rejoués, tous CRC-valides :
  deux requêtes propres et neuf télégrammes étrangers, dont le `200e` différé.
- 99 événements firmware, séquences 15 à 113 consécutives ; aucun trou, aucun débordement,
  aucun redémarrage pendant l'essai. Les sept actions d'expérience sont journalisées.
- Heap libre stabilisée à 295 804 octets après connexion ; minimum 285 812 octets,
  plus grand bloc 270 336 octets. Pas de dérive observée dans cette courte fenêtre.
- Comme à l'étape 2, cela ne prouve pas l'absence de toute perte physique silencieuse,
  ni la stabilité à long terme. Aucun seuil d'endurance ajouté.
- Aucun problème nécessitant une modification du transport ou de la corrélation n'a été
  rencontré. La seule modification firmware nécessaire est l'autorisation des sessions bornées.

Captures privées, ignorées de Git :

- `captures/raw/stage3-baseline-01.jsonl`
- `captures/raw/stage3-active-01.jsonl` — SHA-256
  `68a568571d91aa1575bc71e90e51322715618c0b0f21241295d62def5bddbe4d`

Résultats détaillés et script de vérification locaux dans `.esphome/stage3-analysis.json`
et `.esphome/analyze-stage3.py`. Aucun paquet brut privé ajouté au dépôt.
Rejeu avec l'outil versionné :

```sh
uv run --locked bridgenet replay captures/raw/stage3-active-01.jsonl
```

## Suite

Étape 3 validée pour les deux chemins demandés : lecture synchrone `2000` et lecture
broadcast `2001` avec réponse différée `200e`. Présenter ce bilan avant de commencer
le portage fonctionnel. Pas d'entités métier ajoutées, pas d'écriture autorisée.


## Clôture de l'étape

Version conservée à **0.1.0**. Documentation et tests de non-régression vérifiés ;
captures réelles et analyses détaillées maintenues dans les répertoires privés ignorés.
Le verrouillage `allow_active_reads: false` est rétabli avant le commit. Les valeurs par
défaut du schéma et de la classe C++ restent également désactivées. L'étape 4 n'est pas commencée.

Le firmware verrouillé a été redéployé par OTA chiffré. Après redémarrage, identité
contrôlée par API : une demande d’ouverture de session est rejetée, le mode reste passif,
aucune transaction ni TX capturé pendant ce contrôle. Aucune lecture de registre demandée.
Le test C++ vérifie également le refus des deux lectures autorisées lorsque le verrou
par défaut est actif. Les nouvelles captures de contrôle restent privées et ignorées.
