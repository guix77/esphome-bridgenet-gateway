# Opérations

## Construction et vérification

`python3 tools/dev.py config`, `test`, `build`, puis `verify`. La compilation et son
log sont locaux dans `.esphome/`. Le manifeste `.esphome/verification.json` conserve
les hashes des sources, binaires et partitions, sans valeurs secrètes. La vérification
exige deux slots OTA et au moins 10 % de marge. Un binaire contient les credentials :
ne jamais le publier, même si le YAML est public.

Docker ne monte ni `backups/`, ni `reference/`, ni tout le dépôt. Les seuls montages
sont le YAML, les secrets en lecture seule, les composants, les contraintes de dépendances,
les builds et un cache nommé. Les versions Python internes ESP-IDF sont contraintes par
`dependencies/idf-python.txt` et revérifiées après compilation ; le verrou des composants
ESP-IDF doit correspondre à `dependencies/esp-idf.lock.yaml`.
Aucun conteneur permanent, port publié ou accès USB. Ne pas lancer le Compose historique
sous `reference/`. Compilation réseau la première fois, puis caches locaux ; version
et SHA des dépendances restent figés, indépendamment de la présence du cache.

## Installation initiale — effectuée le 15 décembre 2026

Voir [le bilan](initial-installation.md). La procédure suivante est conservée pour référence ;
les mises à jour ordinaires passent désormais par OTA.

Quand build et vérification réussissent, demander le branchement du Stick **hors bus**
et l'autorisation de flash. Vérifier le port actuel, le modèle, la flash 4 Mio et les
protections sans changer les eFuses. Fermer tout moniteur série. Le port historique est
`/dev/cu.usbmodem101` ; le retrouver si nécessaire avec `ls /dev/cu.*`.
Entrer en bootloader en maintenant le bouton pendant le branchement USB.

Relever le chemin et le hash du `firmware.factory.bin` dans le manifeste. Avec esptool
**5.7.0 natif macOS**, installer l'image complète à l'offset 0 (pas le binaire OTA) :

```sh
esptool --chip esp32c6 --port /dev/cu.usbmodem101 write-flash 0x0 .esphome/build/bridgenet-gateway/build/firmware.factory.bin
```

Adapter le chemin au manifeste réellement généré. Valider boot, API et état électrique
de repos TX avant raccordement eBUS. ESPHome Web manuel est seulement un repli si esptool
ne permet pas cette installation. La validation du transport réel constitue l'étape 2.

## Boucle de développement après installation

Modifier → `test` → `build` → `verify` → `ota --host IP` → `logs --host IP` → capture.
OTA utilise exclusivement la CLI ESPHome Docker et le chiffrement Noise avec la clé API
existante, héritée par `ota.encryption`. Aucun mot de passe OTA ni transfert en clair autorisé. Les logs
et captures utilisent l'API native chiffrée, accessible sans Home Assistant.
Employer l'IP LAN explicite : ni mDNS dans la VM ni `network_mode: host` ne sont requis.
Les ports par défaut sont TCP 6053 (API) et TCP 3232 (OTA ESP32). USB ensuite réservé
à la récupération. Ne pas utiliser `esphome run` ou l'USB pour une mise à jour ordinaire.

## Lectures — validation réelle des deux chemins effectuée

Les deux lectures de l’étape 3 sont validées (voir [stage3.md](stage3.md)). Le firmware
démarre toujours passif et conserve `allow_active_reads: false` par défaut : même une
demande de session ne peut alors autoriser d’émission. Les exemples ci-dessous nécessitent
une nouvelle autorisation et une activation temporaire de cette option par OTA. Rétablir
le verrouillage après les essais. Aucune interrogation automatique ni écriture autorisée.
Aucun outil n'arme implicitement une session.
Une session n'émet rien par elle-même ; elle autorise l'admission de lectures connues,
pour 1 à 300 secondes. Une seule requête en cours, 5 s minimum entre admissions,
fenêtre de résultat de 10 s. Le CLI attend 11 s par registre. Exemples futurs :

```sh
uv run --locked bridgenet --host 192.0.2.10 session 60
uv run --locked bridgenet --host 192.0.2.10 read --destination 7c --command 2000 6313 --output captures/raw/read-6313.jsonl
uv run --locked bridgenet --host 192.0.2.10 read --destination fe --command 2001 6126 --output captures/raw/read-6126.jsonl
uv run --locked bridgenet --host 192.0.2.10 scan --destination 7c --command 2000 6313 6413 --output captures/raw/scan.jsonl
uv run --locked bridgenet --host 192.0.2.10 session 0
```

`scan` est une liste explicite de 20 registres au plus ; prévoir une durée de session
suffisante (environ 11 s par registre). La liste d'autorisation firmware vient du CSV
Aquanext (`research_core.h`), pas des arguments du client. Aucune commande hex arbitraire,
écriture, reset ni découverte d'adresse disponible. Une admission rejetée ou réponse
synchrone absente fait échouer la commande CLI. Pour un broadcast, `broadcast_sent`
confirme seulement l'envoi ; seuls les enregistrements `broadcast_candidate` indiquent
les réponses possibles, sans preuve de causalité. Tous les candidats de la fenêtre
restent capturés ; l'absence de candidat n'est pas une lecture réussie.

Le transport amont ne sait pas retirer une requête de sa file. Au désarmement/expiration
pendant l'attente de transport, les nouveaux départs sont inhibés et le réarmement
requiert un redémarrage. Un handshake déjà commencé peut se terminer. Ne pas promettre
une annulation instantanée ; voir findings.md. Une adresse source 31 observée passivement
interdit aussi l'activation des lectures, pour éviter de partager l'adresse.

## Captures et diagnostics

JSONL v1 : UTC du Mac, session de connexion, identifiant de boot, séquence firmware,
`ms` monotone 32 bits, type, direction et hex. Les blocs UART RX incluent les échos TX ;
le rejeu emploie RX seulement. L'horodatage est logiciel par bloc, sans précision par bit.
La file firmware a 64 événements de 32 octets de données maximum ; les débordements
incrémentent `dropped`. La séquence couvre également les événements perdus. Les ruptures
API et trous de séquence produisent des marqueurs explicites. Le client ne réessaie pas
une lecture ni ne réarme une session après déconnexion : relancer une capture crée une
nouvelle session, la perte reste visible. Une continuité sans perte doit être mesurée.

Les trames décodées par le hub sont CRC-valides ; le flux UART brut conserve aussi les
inconnues et erreurs. `stats` expose CRC, arbitrages perdus, compteurs RX, requêtes,
heap libre/minimale et plus grand bloc. Les causes fines d'échec transport nécessitent
les logs amont à niveau DEBUG lors d'une investigation dédiée. Les flags/codes bruts
ne sont pas remplacés par des interprétations Nimbus. Le rejeu signale les restes
tronqués et repart d'un SYN après une coupure ; les durées originales ne sont pas simulées.

## Récupération du firmware original

Ne jamais modifier ou remplacer le dump. Le fichier `.sha256` d'origine est l'autorité
locale. Après autorisation, Stick hors bus, checksum valide, bootloader et port retrouvés :

```sh
(cd backups && shasum -a 256 -c ebusd-adapter-stick-c6-original-2026-12-14.bin.sha256)
esptool --chip esp32c6 --port /dev/cu.usbmodem101 write-flash --flash-mode keep --flash-freq keep --flash-size keep 0x0 backups/ebusd-adapter-stick-c6-original-2026-12-14.bin
esptool --chip esp32c6 --port /dev/cu.usbmodem101 verify-flash 0x0 backups/ebusd-adapter-stick-c6-original-2026-12-14.bin
```

Pas d'effacement préalable, pas de modification des eFuses. Le dump complet restaure
les partitions et la configuration d'origine. Vérifier le boot avant rebranchement au bus.
Cette procédure est documentée ; elle n'a pas été exécutée dans ce projet.

## Stage 4 decoding and replay

The capture format remains JSONL v1. New logical frame records include structural
register decoding and synchronous request context. `replay` adds register summaries;
`diff.same_registers` compares those summaries independently of frame grouping.
Pending UART bytes at capture boundaries are reported as fragments and never
promoted to valid register observations. See [stage 4](stage4.md) for the compact
entry schema, supported commands, provenance and validation limits.

These offline additions do not change live-read policy. Keep active reads locked
by default; stage 5 and any new active experiments require a new user instruction.
