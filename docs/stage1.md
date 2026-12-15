# Étape 1 — résultat du 15 décembre 2026

Bilan historique du premier jalon ; état courant dans [stage2.md](stage2.md).

Étape réalisée hors matériel. Aucun flash, aucune connexion au Stick, aucune requête bus.
Le transport `ebus` amont utilisé est inchangé, checkout propre au commit prévu.

## Livré

- Docker CLI ARM64, image ESPHome 2026.11.0 fixée par digest ; framework ESP-IDF 5.5.6.
  La construction observée utilise le constructeur ESP-IDF natif d'ESPHome, pas PlatformIO ;
  `platform_version` reste explicite dans le YAML pour la configuration compatible amont.
- Versions des composants ESP-IDF et de son environnement Python relevées et contrôlées ;
  contraintes pip montées en lecture seule. Dépendances des outils Mac verrouillées par uv.
- Firmware passif au boot, capture UART RX/TX bornée, trames inconnues conservées,
  diagnostics et actions API de lecture typées, sans endpoint d'écriture ou hex arbitraire.
- CLI Mac : capture JSONL, statistiques, sessions explicites, lecture, listes de lecture,
  rejeu et comparaison de captures ; aucune dépendance au serveur Nestor.
- Commandes distinctes config/test/build/verify/ota/logs et clean. Pas de flash USB automatique.
  Le manifeste privé associe binaires et empreintes des entrées de compilation, secrets compris :
  une modification de ces entrées ou du binaire impose une nouvelle compilation avant OTA.
- AGENTS.md, opérations, restauration et notices GPL. Les références locales restent intactes.

## Vérification

- Configuration validée ; compilation initiale, incrémentale puis **reconstruction propre** réussies.
- **8 tests Python** réussis, deux exécutables de tests C++ réussis : politiques de lecture,
  rejet des écritures, saturation, cycle de vie du composant réel avec transport simulé,
  sessions, délais, wrap de millis, conflits d'adresse, candidats broadcast, pertes et rejeu.
- Les tests CLI simulent l'API : aucune connexion réseau au chauffe-eau dans les tests.
- Binaire OTA : **860 400 octets** ; deux slots de **1 835 008 octets**, marge **53,11 %**.
- RAM statique indiquée par le build : **150 995 / 452 112 octets (33,4 %)**.
  Ce chiffre ne mesure pas la heap restante en fonctionnement sous Wi-Fi/API.
- `esptool image-info` : cible ESP32-C6, flash 4MB, checksum et hash de validation valides,
  application ESPHome 2026.11.0, ESP-IDF v5.5.6.
- API et OTA chiffrés avec la clé API existante ; chiffrement OTA obligatoire, sans mot de passe.
  Les drapeaux générés sont contrôlés par `verify`. UART debugger présent ; écoute seule configurée.
  Firmware recompilé après cette correction du 15 décembre.
- Sauvegarde originale toujours conforme à son SHA ; secrets, sauvegardes et binaires ignorés.
  Recherche des valeurs secrètes dans les fichiers publics : aucune occurrence.

Les hashes exacts et chemins sont dans `.esphome/verification.json` (privé). Le binaire
initial à installer est `.esphome/build/bridgenet-gateway/build/firmware.factory.bin` ;
`firmware.ota.bin` sert aux mises à jour suivantes. Les dates de build étant incorporées,
une reconstruction propre ne garantit pas des binaires identiques octet pour octet.

## Suite

Le firmware est prêt pour demander le branchement du Stick **hors bus** et l'autorisation
du flash initial via esptool natif. Aucun résultat matériel n'est encore revendiqué :
repos TX, boot, réception physique, stabilité des captures, accès LAN/API et OTA restent
à vérifier à l'étape 2. Les lectures réelles attendront la validation passive (étape 3).

La continuité des captures réseau n'est pas garantie par l'API de logs : les pertes sont
signalées, pas masquées. La file amont ne permet pas l'annulation ; une échéance transport
bloquée nécessite un redémarrage avant réarmement (voir findings.md).
