# Wio-E5 Water Level Monitor

Spec-driven firmware project for a battery-powered, ultra-low-power water level sensor based on the **Seeed Wio-E5 Dev Kit (STM32WLE5JC)** and a **TL-136 4–20 mA water level sensor**. Telemetry is delivered over **LoRaWAN** and forwarded to **Home Assistant** via an MQTT bridge.

## Goals

- Battery life ≥ 2 years on 2× AA lithium (target, to be validated by the power budget).
- Report water level + battery status periodically; suppress redundant transmissions.
- Guaranteed heartbeat at least every 24 h.
- Easy Home Assistant integration via MQTT auto-discovery.
- Designed to accept a future solar + Li-ion charging front-end with no firmware redesign.

## Repository layout

```
wio-waterlevel/
├── README.md                  — this file
├── docs/
│   ├── specs/                 — product / hardware / firmware / test specs
│   ├── adr/                   — architecture decision records
│   └── integrations/          — Home Assistant MQTT discovery examples
├── hardware/                  — schematics, BOM, wiring notes
├── firmware/                  — STM32CubeIDE project skeleton
│   └── Core/{Src,Inc}/
└── tests/                     — HIL / bench test procedures
```

## Spec-driven workflow

1. A change starts as an update to one of the documents under `docs/specs/` or a new ADR under `docs/adr/`.
2. Requirements in `docs/specs/requirements.md` are tagged `REQ-xxx` and referenced from code, tests, and commit messages.
3. No feature lands without (a) a spec section, (b) a test in `tests/`, and (c) a requirement ID it satisfies.

## Quick index

- Requirements → `docs/specs/requirements.md`
- Hardware spec → `docs/specs/hardware.md`
- Firmware architecture → `docs/specs/firmware-architecture.md`
- Power budget → `docs/specs/power-budget.md`
- Test plan → `docs/specs/test-plan.md`
- ADRs → `docs/adr/`
- Home Assistant integration → `docs/integrations/home-assistant-mqtt.md`
- Task backlog → `docs/backlog.md`
