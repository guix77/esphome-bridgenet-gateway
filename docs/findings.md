# Findings

- 2026-12-14 : cadrage compatible sur 3 163 télégrammes Nimbus valides (audit).
  Ce résultat ne valide ni le Stick exact ni les timings actifs Aquanext.
- 2026-12-15 : la file amont n'offre pas d'annulation. Une expiration alors qu'une
  requête attend encore le transport interdit de réarmer avant redémarrage.
  Une transaction déjà commencée peut terminer son handshake après désarmement.
  Ne pas simuler une annulation en réutilisant la file et ne pas modifier le transport sans preuve.
- Les réponses broadcast sont des candidats corrélés par registre et fenêtre temporelle,
  sans preuve de causalité ; plusieurs candidats restent enregistrés dans la fenêtre.

- 2026-12-15 : correction OTA après remarque utilisateur. ESPHome 2026.11.0 accepte
  `ota.encryption:` sans clé explicite : celle de l’API est héritée et le chiffrement
  devient obligatoire. Le mot de passe généré a été supprimé ; les trois secrets
  initiaux sont conservés. Source : schéma du composant `esphome/ota` de l’image figée.

- 2026-12-15 : premier flash USB vérifié sur C6FH4 révision 0.2, 4 Mio.
  Après les resets USB de cette session, le ROM indiquait un mode téléchargement ;
  un débranchement/rebranchement sans bouton a permis le démarrage de l’application.
  Ne pas confondre la réussite de verify-flash et la réussite du démarrage.
  Ouverture de contrôle USB finale en lecture seule, sans commandes DTR/RTS.
  API native chiffrée et ports API/OTA accessibles depuis Docker, hors bus.

- 2026-12-15 : hostname changé en `esphome-bridgenet-gateway` à la demande utilisateur.
  Premier déploiement OTA chiffré via CLI ESPHome Docker réussi ; nouveau nom confirmé
  par l’API chiffrée après redémarrage, mode passif conservé sans transaction eBUS.

- 2026-12-15 : configuration par défaut validée par l’utilisateur pour les futures installations :
  `name: bridgenet-gateway`, `name_add_mac_suffix: true`, `friendly_name: BridgeNet Gateway`.
  Le dépôt conserve son nom `esphome-bridgenet-gateway`. ESPHome 2026.11.0 limite le nom
  de base à 24 caractères avec suffixe MAC ; le nom précédent (25 caractères) est refusé.
  Déploiement OTA chiffré réussi. Nom API confirmé : `bridgenet-gateway-d0dcd4` ;
  ESPHome suffixe également le nom convivial à l’exécution : `BridgeNet Gateway d0dcd4`.
  La valeur YAML reste exactement `friendly_name: BridgeNet Gateway`. Mode passif confirmé.

- 2026-12-15 : étape 2 passive, capture 45 s : 11 télégrammes 2010 CRC-valides,
  callbacks et rejeu brut identiques, 9 correspondances current_heating_mode et 2 da46
  déjà en recherche. Aucun TX, trou de séquence, débordement ou reset observé.
  Résultats/limites dans stage2.md ; lectures actives toujours verrouillées.

- 2026-12-15 : étape 3, 2000/7c/6313 → 20,2 °C ; 2001/fe/6126 → 200e de 77,
  consigne 55 °C, limites annoncées 40–70 °C. Deux transactions réussies, zéro perte
  d’arbitrage/CRC/débordement, capture et corrélation vérifiées. Voir stage3.md.
  Ne pas remplacer sans analyse la borne HA 75 °C par le maximum 70 °C observé ici.

- Clôture de l’étape 3 : `allow_active_reads: false` rétabli dans la configuration
  et déployé par OTA. Refus de session vérifié en réel ; aucun nouveau registre interrogé.
  Version 0.1.0 conservée, étape 4 non commencée.

- 2026-12-15: stage 4 structural decoder implemented without upstream transport
  changes. C++/Python agree on 3,195 valid historical telegrams, including 32
  Aquanext telegrams. Aquanext `d69a` composite frames structurally contain
  `d69a` and `c29a`; independent device semantics remain unproven.
- 2026-12-15: encrypted OTA and a 45-second passive capture validate embedded
  decoding against Python. Twelve complete raw telegrams match callbacks; one
  final callback has only a partial UART export at disconnect. Replay now exposes
  boundary fragments instead of silently discarding them. No TX, new active read,
  overflow or reset observed. Details and limits: stage4.md.
