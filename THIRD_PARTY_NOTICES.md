# Third-party notices

This project is distributed under GPL-3.0 (see LICENSE).

- The external `ebus` component is used unmodified from
  [CommunityFirmware/esphome-ebus](https://github.com/CommunityFirmware/esphome-ebus),
  commit `05f3c9617dd7267bcb0e83d292aa50e46b3e964c`, GPL v3.
  It is fetched by ESPHome; its licence and original notices remain in its checkout.
- `tools/bridgenet_cli/telegram.py` adapts `src/ebusnimbus/telegram.py` from
  [koszoaron/ebusd-ariston-nimbus](https://github.com/koszoaron/ebusd-ariston-nimbus),
  commit `52e54c7a52411048d5a8c6ab6e3935a4fa179159`, GPL v3.
  Change: numeric addresses replace the Nimbus-specific topology table.
- `research/captures/nimbus-clock-wire.txt` selects three clock telegrams from
  the same pinned Nimbus heat-request fixture, GPL v3; original timestamps and
  transformations are recorded in the capture provenance document.
- `tests/fixtures/nimbus-wire.txt` contains the first 20 wire telegrams from that
  project's `tests/fixtures/heat_request_20261007.log`, timestamps omitted, same licence.
- The Aquanext configuration under `reference/` is the user's supplied functional baseline.
  Its original comments and source acknowledgements are preserved.
- `components/bridgenet_aquanext/error_labels.h` preserves the supplied reference error
  table, including its Hybrid/Nimbus provenance and unverified Aquanext applicability.
  The original source acknowledgements remain in reference/ebusd/config/_templates.csv.
- ESPHome and its ESP-IDF/toolchain dependencies retain their respective upstream licences.
  Redistributed firmware must include corresponding buildable sources and dependency notices.
- `components/bridgenet/decoder.h` and `tools/bridgenet_cli/payload.py` adapt the
  register-list layouts and width classification from `src/ebusnimbus/payload.py`
  in [koszoaron/ebusd-ariston-nimbus](https://github.com/koszoaron/ebusd-ariston-nimbus/blob/52e54c7a52411048d5a8c6ab6e3935a4fa179159/src/ebusnimbus/payload.py),
  commit `52e54c7a52411048d5a8c6ab6e3935a4fa179159`,
  [GPL v3](https://github.com/koszoaron/ebusd-ariston-nimbus/blob/52e54c7a52411048d5a8c6ab6e3935a4fa179159/LICENSE).
  Changes: bounded C++ implementation, numeric addresses, structural output,
  explicit partial-prefix/error reporting, no automatic signedness, scaling or
  device semantics. Partial masks remain unsupported. Existing upstream notices
  and licence are available in the linked repository above. Its configuration,
  register database and MIT-derived configuration snippets are not imported by
  these decoder adaptations.

- The Aquanext wire files under `research/captures/` contain owner-supplied
  minimal excerpts for passive framing, grouped reads and normal/reduced setpoint
  writes,
  distributed under this project's
  GPL v3. Source hashes, exact selection and omitted metadata are documented in
  [capture provenance](research/captures/README.md).

- The native calendar round-trip checks in
  `components/bridgenet_aquanext/publication.h` and the test harness in
  `tests/test_native_time.py` adapt
  [Aldes vacation_time.h](https://github.com/guix77/esphome-aldes-usb-gateway/blob/ae72dd5755f45fb78ceb88a974f442e49ed44506/components/aldes_usb/vacation_time.h)
  and [test_native_time.py](https://github.com/guix77/esphome-aldes-usb-gateway/blob/ae72dd5755f45fb78ceb88a974f442e49ed44506/tests/test_native_time.py)
  (source blob `01d7d6ebb5f3af7dc8acd05b45603464d5679bc4`).
  Changes: BridgeNet calendar fields and existing component test suites, native
  offset-difference fold check instead of a minute scan, timezone readiness and
  epoch-based clock drift checks. Original work is MIT licensed,
  Copyright (c) 2026 Guillaume Duveau. The permission notice is retained in
  [licenses/Aldes-MIT.txt](licenses/Aldes-MIT.txt).

- Local date/time preparation in `components/bridgenet_aquanext/holiday_end.cpp`
  adapts [Aldes VacationDateTime](https://github.com/guix77/esphome-aldes-usb-gateway/blob/5754e9e7b8b0bd385dd0b4b77991952f6cc427dd/components/aldes_usb/aldes_usb.cpp),
  commit `5754e9e7b8b0bd385dd0b4b77991952f6cc427dd`, source blob
  `df5eff2fb5ffd3afd43dd5996938bb514fe0cd23`.
  Changes: one holiday end date, BridgeNet minute-resolution validation and an
  explicit Program holidays button; edited preparation remains independent of
  observed device state. Original work is MIT licensed,
  Copyright (c) 2026 Guillaume Duveau. The permission notice is retained in
  [licenses/Aldes-MIT.txt](licenses/Aldes-MIT.txt).

No original adapter firmware, private configuration, credentials or complete
private capture is distributed. The supplied historical reference files retain
original wording and source acknowledgements; their preservation is documented
in [reference provenance](reference/README.md).

- Public Web artifact packaging in `tools/web.py` adapts manifest and dependency
  notice collection patterns from
  [Aldes build-web.py](https://github.com/guix77/esphome-aldes-usb-gateway/blob/main/scripts/build-web.py).
  The Aldes MIT permission notice is retained in [licenses/Aldes-MIT.txt](licenses/Aldes-MIT.txt).

- Package validation and ESPHome container jobs adapt direct CLI invocation,
  separate output capture and synthetic-fixture patterns from Aldes
  [package_configs.py](https://github.com/guix77/esphome-aldes-usb-gateway/blob/f391d8510d3082e10457dd73b36c5a9f87c4d009/tests/package_configs.py),
  [check_remote_packages.py](https://github.com/guix77/esphome-aldes-usb-gateway/blob/f391d8510d3082e10457dd73b36c5a9f87c4d009/tests/check_remote_packages.py)
  and [CI](https://github.com/guix77/esphome-aldes-usb-gateway/blob/f391d8510d3082e10457dd73b36c5a9f87c4d009/.github/workflows/ci.yml).
  Changes: BridgeNet package assertions, separate temporary profile caches and
  narrow local Docker mounts. The Aldes MIT permission notice is retained in
  [licenses/Aldes-MIT.txt](licenses/Aldes-MIT.txt).
