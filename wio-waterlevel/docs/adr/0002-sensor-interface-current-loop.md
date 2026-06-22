# ADR-0002: Interface the TL-136 as a switched 4–20 mA current loop

- Status: Accepted
- Date: 2026-04-14

## Context

The TL-136 is a submersible hydrostatic water level sensor with a 4–20 mA output. The sensor itself draws 4–20 mA continuously when powered, which is unacceptable for a battery device if left always-on.

## Decision

Power the loop through a **high-side P-MOSFET** driven by `LOOP_EN`. Measure the loop current via a **150 Ω 0.1 % shunt to GND**, sampled by the STM32 ADC after a 200–500 ms warm-up. Convert mA → mm in firmware using a configurable `TANK_RANGE_MM` constant.

## Consequences

- Sensor is off except during the measurement window; per-sample energy is bounded by the warm-up time (see `power-budget.md`).
- ADC input sees 0.6–3.0 V, well within STM32 ADC range without dividers.
- Shunt tolerance directly affects accuracy — use 0.1 % thin-film.
- Warm-up time is a power-budget knob and must be validated on bench.

## Alternatives considered

- **Always-on loop.** Rejected: even 4 mA × 24 h = 96 mA·h/day, killing battery life.
- **0–5 V or 0–10 V analog variant.** Rejected per user direction, and would require a divider + higher common-mode tolerance.
- **Digital pressure sensor (I²C, e.g. MS5837) instead of TL-136.** Not what the user has; noted as a future option in `requirements.md` (Q1 range).
