# Test Plan

Each test case cites the requirements it covers.

## Unit tests (host, on firmware logic where practical)

- **UT-01** `payload.c`: encode/decode round-trip for all flag combinations. (REQ-103)
- **UT-02** `sensor.c`: mA → mm conversion across 4, 12, 20 mA and out-of-range values. (REQ-001, REQ-002)
- **UT-03** `battery.c`: SoC lookup monotonicity for L91 curve. (REQ-003)
- **UT-04** `state_machine.c`: delta suppression — no TX when |Δ| < threshold and heartbeat not due. (REQ-007)
- **UT-05** `state_machine.c`: heartbeat forces TX once per 24 h regardless of delta. (REQ-008)
- **UT-06** `persist.c`: last-tx state survives simulated reset (mock backup regs). (REQ-102)

## Bench tests (with device)

- **BT-01** Cold-boot TX: device transmits within 60 s of power-on. (REQ-009)
- **BT-02** Range sweep: inject 4, 8, 12, 16, 20 mA from a loop calibrator; verify reported mm matches within ±1 % of TL-136 range. (REQ-001)
- **BT-03** Brown-out recovery: drop VBAT to 2.4 V, release; device rejoins and resumes. (REQ-101)
- **BT-04** Downlink config: send each of commands 1–5; verify behavior and persistence across reset. (REQ-010, REQ-102)
- **BT-05** Delta suppression: hold level stable for 6 h; expect zero uplinks. Then change level > threshold; expect one uplink. (REQ-007)
- **BT-06** Heartbeat: hold level stable for 25 h; expect exactly one heartbeat uplink with `flags.heartbeat=1`. (REQ-008)
- **BT-07** Payload DR0 fit: inspect sent payload length ≤ 11 bytes. (REQ-103)

## Power tests

- **PT-01** Sleep current ≤ 2.5 µA at 3.0 V. (REQ-100)
- **PT-02** One full sample cycle ≤ 15 000 µA·s. (REQ-100)
- **PT-03** One full TX cycle ≤ 4 500 µA·s @ SF7. (REQ-100)
- **PT-04** 24 h average current ≤ 20 µA at default cadence with ~4 TX/day. (REQ-100)

## Integration tests (end-to-end)

- **IT-01** LoRaWAN OTAA join against TTN/ChirpStack test application. (REQ-004)
- **IT-02** MQTT bridge publishes `homeassistant/sensor/<dev>/config` topics and Home Assistant auto-discovers two entities: water level and battery. (REQ-005)
- **IT-03** Force a TX via HA (service call on bridge), verify device receives the downlink and transmits. (REQ-010)
- **IT-04** Run for 7 days; verify ≥ 7 heartbeats present in HA history and no gap > 25 h. (REQ-008)
