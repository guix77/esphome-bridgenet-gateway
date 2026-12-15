# Installation initiale — 15 décembre 2026

Flash explicitement autorisé par l'utilisateur, Stick connecté au Mac et bus eBUS débranché.

- Port USB effectif vérifié : `/dev/cu.usbmodem101`, disponible sans autre moniteur ouvert.
- esptool macOS **5.7.0** : **ESP32-C6FH4, révision 0.2, flash intégrée 4 Mio**.
- Secure Boot et Flash Encryption désactivés ; aucune eFuse modifiée.
- Image complète `firmware.factory.bin` installée à l'offset 0 : **925 936 octets**.
- SHA-256 de l'image installée : `5c906702c5f3ab8fb6073bdff96accaa20bb29a242283a73a32fac1e6fd0b470`.
- Vérification automatique après écriture puis commande indépendante `verify-flash` réussies.
- Après les resets USB, le ROM restait en mode téléchargement. Le débranchement/rebranchement
  sans bouton effectué par l'utilisateur a permis de démarrer l'application.
- Wi-Fi et API native **chiffrée avec la clé existante** vérifiés ; diagnostics reçus par le CLI Mac.
- Depuis Docker Colima, TCP **6053** (API) et **3232** (OTA) accessibles à l'IP LAN constatée.
  L'IP privée et le port sont conservés dans `.esphome/device.json` ; DHCP peut changer l'IP.
- Diagnostics hors bus : `passive=true`, `busy=false`, `wedged=false`, aucun succès/échec
  de transaction, aucune trame/réponse, aucune perte du tampon signalée pendant ce contrôle.
  Un octet RX isolé observé hors bus ne constitue pas un télégramme eBUS valide.
- Heap libre observée : environ **297 ko**, minimum de boot/session **289 104 octets**,
  plus grand bloc libre **278 528 octets**. Mesures hors bus, pas un test de charge.
- Sauvegarde originale toujours conforme à son empreinte ; aucune modification du dump.

Les journaux restent privés dans `.esphome/initial-*.log`, `power-cycle-boot.log` et
`initial-api-stats.jsonl`. Aucun mot de passe OTA ajouté ; chiffrement OTA requis dans le firmware.

Les mises à jour ordinaires passent désormais exclusivement par **OTA via la CLI ESPHome Docker**.
Le premier téléversement OTA chiffré a ensuite réussi le 15 décembre, lors du renommage en
`esphome-bridgenet-gateway` ; nom et mode passif confirmés après redémarrage. USB réservé
ensuite à la récupération.

Le bus reste débranché : état électrique TX au repos, écoute physique et stabilité sous trafic
restent à valider. Aucune session de lecture active n'a été armée, aucune requête eBUS envoyée.
