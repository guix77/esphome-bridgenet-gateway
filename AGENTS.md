# BridgeNet gateway — session continuity

- Étape 1 terminée : lire docs/stage1.md pour le bilan et les limites matérielles.
- Lire README.md et docs/operations.md ; l'audit initial est dans docs/audit-2026-12-14.md.
- Flash initial explicitement autorisé et effectué le 15 décembre 2026 via esptool 5.7.0 natif.
- Boot et API chiffrée validés hors bus ; lire docs/initial-installation.md.
- Adresse LAN constatée et diagnostics privés dans .esphome/device.json ; résoudre à nouveau si DHCP change.
- Bus reconnecté par l’utilisateur ; étape 2 passive validée sur une capture courte, voir docs/stage2.md.
- Étape 3 validée le 15 décembre : 2000/7c/6313 et 2001/fe/6126, voir docs/stage3.md.
- Étape 3 finalisée : `allow_active_reads: false` par défaut ; aucune session ne peut s’armer.
- Do not start stage 5 without a new user instruction.
- USB ensuite réservé à la récupération. Mises à jour ordinaires par CLI ESPHome Docker/OTA.
- Valeurs par défaut à conserver pour les futures installations : `name: bridgenet-gateway`,
  `name_add_mac_suffix: true`, `friendly_name: BridgeNet Gateway`. Le hostname effectif inclut le suffixe MAC.
- Premier OTA chiffré vérifié le 15 décembre.
- OTA : `encryption:` hérite de la clé API existante ; aucun mot de passe OTA supplémentaire.
- Conserver les trois secrets existants. Ne jamais afficher, versionner ou monter backups/ dans Docker.
- Ne jamais modifier/écraser le dump original. Vérifier son SHA avant toute restauration.
- Le transport ebus amont est figé au SHA dans gateway.yaml ; ne le modifier que sur preuve reproductible.
- Firmware passif au boot, aucune sonde automatique. Aucune écriture de paramètre sans validation utilisateur.
- Ne jamais envoyer de commandes de scan 203a/203b, reset 2034, ni hex arbitraire.
- Lecture dynamique limitée aux tuples du référentiel ; session explicite, durée et débit bornés.
- Toute expérimentation active réelle attend la validation du transport passif (étapes 2 puis 3).
- reference/ est le contrat Aquanext, avec commentaires et pistes ; ne pas substituer un catalogue Nimbus.
- Distinguer preuves Aquanext, hypothèses et résultats d'autres appareils ; consigner findings.md.
- Docker local actif : Colima. Ne pas changer le contexte global ni installer Dashboard/add-on.
- Utiliser tools/dev.py pour config/build/verify/ota/logs ; IP LAN explicite pour les commandes réseau.
- Ne pas utiliser esphome run : compilation et déploiement doivent rester des actions distinctes.
- Dépendances figées dans compose.yaml, gateway.yaml et uv.lock ; uv run --locked pour les outils.
- Validation pertinente : uv run --locked pytest ; tools/dev.py test ; config/build/verify.
- Les captures réelles vont dans captures/raw/ (ignoré), les binaires dans .esphome/ (ignoré).
- Les sorties de config et compilation sont privées, ne pas les copier dans la documentation publique.
- Conserver licences/provenances ; aucune publication de secrets, dumps ou captures privées.

- Toute nouvelle lecture nécessite une autorisation, une activation temporaire en configuration/OTA et une session bornée.
- Capture courte uniquement pour valider ; aucune endurance 30 min/24 h préalable.
- Distinguer lectures logicielles du pad TX et mesures électriques physiques.
- All new repository content must be in English: code, comments, documentation,
  tests, logs, CLI text and commit messages. Existing files will be harmonized in
  a dedicated commit after stage 4 validation. User-facing conversation stays French.
- Stage 4 generic decoding is validated by historical replay and passive OTA on
  15 December 2026; see docs/stage4.md for coverage and capture-boundary limits.
  Active reads remain locked. No HA entity migration or new register research yet.
