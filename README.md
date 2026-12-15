# esphome-bridgenet-gateway

Passerelle ESPHome native pour BridgeNet sur eBUS. Premier appareil :
Chaffoteaux Aquanext Split Inverter 270 L. Transport amont réutilisé sans modification ;
aucune dépendance ebusd, MQTT, cloud ou Nestor à l'exécution.

Stage 4 is complete: generic register decoding is validated by historical replay
and a short passive capture after encrypted OTA. Version remains **0.1.0**.
The firmware starts in listen-only mode with `allow_active_reads: false`;
new active reads require explicit authorization, temporary OTA enablement and a
bounded session. No Home Assistant entity migration or bus writes are included.
See [stage 4](docs/stage4.md) for coverage and capture-boundary limits, and
[stage 3](docs/stage3.md), [stage 2](docs/stage2.md),
[installation](docs/initial-installation.md) and [stage 1](docs/stage1.md)
for the earlier validation history. Stage 5 has not started.

Configuration par défaut pour toutes les installations : `name: bridgenet-gateway`,
`name_add_mac_suffix: true`, `friendly_name: BridgeNet Gateway`. Le hostname effectif
est le nom de base suivi du suffixe MAC propre à chaque appareil. ESPHome ajoute
également ce suffixe au nom convivial annoncé à l’exécution.

## Depuis le Mac

```sh
python3 tools/dev.py config
python3 tools/dev.py test
python3 tools/dev.py build
python3 tools/dev.py verify
```

ESPHome s'exécute exclusivement dans Docker local, sans Dashboard. Le contexte par défaut
est `colima` ; `BRIDGENET_DOCKER_CONTEXT` peut le remplacer pour cette commande seulement.
L'image, le transport, le framework et les outils Python sont figés. `uv.lock` verrouille
les dépendances Python et leurs hashes ; aucun secret dans les arguments de commande.

Après autorisation et installation initiale USB native macOS, mises à jour **OTA** :

```sh
python3 tools/dev.py ota --host 192.0.2.10
python3 tools/dev.py logs --host 192.0.2.10
uv run --locked bridgenet --host 192.0.2.10 capture --seconds 60 --output captures/raw/session.jsonl
uv run --locked bridgenet --host 192.0.2.10 stats
uv run --locked bridgenet replay captures/raw/session.jsonl
uv run --locked bridgenet diff captures/raw/avant.jsonl captures/raw/apres.jsonl
```

Remplacer l'IP d'exemple par l'IP LAN réelle. Les captures ne sont jamais écrasées.
Voir [opérations](docs/operations.md) pour le premier flash, les sessions de lecture et les limites.
Votre `secrets.yaml` existant est réutilisé. OTA chiffré hérite de la clé API existante ;
aucun secret OTA supplémentaire.
Binaires, logs de compilation, captures réelles et sauvegardes restent privés et ignorés par Git.

[Audit et architecture](docs/audit-2026-12-14.md) · [Connaissances](docs/findings.md) ·
[Notices tierces](THIRD_PARTY_NOTICES.md) · [GPL v3](LICENSE)

## Stage 4: register decoder

The structural decoder handles variable register lists in `2010`/`200f` (with
flags), `2020` (without flags), synchronous `2000` replies and `2001`/`200e`
value/limit replies. `replay` now includes register-level results and a small
Aquanext validation profile; `diff` also compares register summaries independently
of frame grouping. Raw captures remain authoritative. See [stage 4](docs/stage4.md)
for evidence, format details and limitations.

Offline C++/Python cross-check on private JSONL captures or historical ebusd logs:

```sh
uv run --locked python tools/validate_replay.py captures/raw/session.jsonl
```
