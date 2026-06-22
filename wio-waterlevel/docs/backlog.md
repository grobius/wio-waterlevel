# Task Backlog

Ordered roughly by dependency. Each task cites the requirements it drives.

**Legend:** `[ ]` not started · `[~]` in progress / code-complete but unverified · `[x]` done.

> **Status (updated 2026-06-22):** The firmware skeleton is implemented in C —
> `sensor.c`, `battery.c`, `persist.c`, `payload.c`, and `state_machine.c` all
> contain working logic, and the TTN/ChirpStack decoder is written. What remains
> for Milestone 2 is the CubeMX project, the real HAL/LoRaMAC platform hooks
> (currently `extern` stubs), and unit tests. Milestones 0/1 (spec freeze and
> hardware bring-up) are still open and gate end-to-end validation.

## Milestone 0 — Spec freeze
- [ ] **T-000** Answer open questions Q1–Q7 in `requirements.md` and close them.
- [ ] **T-001** Confirm LoRaWAN region and network (TTN / ChirpStack / Helium) → update ADR-0001.

## Milestone 1 — Hardware bring-up
- [ ] **T-100** Build breadboard: Wio-E5 Dev Kit + P-MOSFET loop switch + 150 Ω shunt + TL-136 + 2× AA lithium holder. (REQ-200/201/202)
- [ ] **T-101** Bench-verify ADC readings against a loop calibrator at 4/8/12/16/20 mA. (BT-02)
- [ ] **T-102** Measure TL-136 settling time after `LOOP_EN`; set `LOOP_WARMUP_MS` to the minimum that meets accuracy.
- [ ] **T-103** Measure STOP2 sleep current; target ≤ 2.5 µA. (PT-01)
- [ ] **T-104** Reserve + lay out solar charger footprint (CN3791 or BQ25570) for future rev. (REQ-204)

## Milestone 2 — Firmware core
- [ ] **T-200** CubeMX project setup (RTC, LPTIM, ADC, SUBGHZ, LoRaWAN middleware).
- [~] **T-201** Implement `sensor.c` against HAL. _Logic + mA→mm scaling done; `platform_adc_read_mv` hook and UT-02 still pending._ (UT-02)
- [~] **T-202** Implement `battery.c` with L91 curve. _SoC lookup + interpolation done; UT-03 pending._ (UT-03)
- [~] **T-203** Implement `persist.c` against RTC backup registers. _Done (config now packed in BKP4 + heartbeat in BKP6); UT-06 pending._ (UT-06, REQ-102)
- [~] **T-204** Implement `state_machine.c` — sample/evaluate/transmit loop with suppression + heartbeat. _Done, incl. failed-TX retry and folded heartbeat; UT-04/05 pending._ (UT-04, UT-05, REQ-007, REQ-008)
- [ ] **T-205** Wire `lorawan_glue.c` to LmHandler; OTAA join works end-to-end. _Glue interface scaffolded; LmHandler wiring not yet done._ (IT-01)
- [~] **T-206** Cold-boot uplink. _Implemented (`s_boot_tx_pending` + retry on failed send); bench verification pending._ (BT-01, REQ-009)

## Milestone 3 — Integration
- [x] **T-300** Write payload decoder JS for TTN/ChirpStack — now also derives `level_pct`. (docs/integrations)
- [ ] **T-301** Stand up MQTT bridge; publish auto-discovery configs once per device. (REQ-005, IT-02)
- [ ] **T-302** Add HA dashboard card: level + battery + sensor-fault binary sensor.
- [ ] **T-303** Add HA button to force uplink via downlink CMD_FORCE_TX. (IT-03)

## Milestone 4 — Validation
- [ ] **T-400** 7-day burn-in with synthetic level changes; verify ≥ 7 heartbeats and no gaps > 25 h. (IT-04)
- [ ] **T-401** 24-h integrated current measurement; update `power-budget.md` with measured numbers. (PT-04)
- [ ] **T-402** Brown-out recovery test. (BT-03)
- [ ] **T-403** Downlink config persistence across reset. (BT-04)

## Milestone 5 — Nice-to-have (open questions)
- [ ] **T-500** FUOTA over LoRaWAN (Q5).
- [ ] **T-501** MEMS tilt/tamper wake (Q3).
- [ ] **T-502** Local alarm output (Q4).
- [ ] **T-503** Solar + Li-ion rev B PCB. (REQ-204)
