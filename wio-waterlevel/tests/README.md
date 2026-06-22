# Tests

Test procedures and host-side unit tests for the firmware.

The spec-driven workflow (see top-level `README.md`) requires every feature to
land with a test referencing a requirement ID. The catalogue of test IDs
(UT-/IT-/BT-/PT-) lives in `../docs/specs/test-plan.md`; this directory holds
the actual implementations.

Status: **not yet started** — placeholder for Milestone 2+ tests.

Planned contents:

- `unit/` — host-compiled unit tests for pure logic (no HAL):
  - `test_sensor.c` — mA→mm scaling and fault window (UT-02, T-201).
  - `test_battery.c` — L91 SoC curve interpolation (UT-03, T-202).
  - `test_persist.c` — BKP pack/unpack round-trip incl. BKP4/BKP6 split (UT-06, T-203).
  - `test_state_machine.c` — suppression, heartbeat, boot/forced retry (UT-04, UT-05, T-204).
  - `test_payload.c` — uplink encode / downlink decode (REQ-103).
- `bench/` — HIL / bench procedures (BT-/PT-/IT- series) per `test-plan.md`.

The pure-logic modules already compile without the STM32 HAL — the `platform_*`
functions are `extern` hooks that a test harness can stub, which is the intended
seam for `unit/`.
