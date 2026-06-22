# Power Budget

Values are engineering estimates from datasheets (STM32WLE5, SX126x radio section of the Wio-E5 module, TL-136 loop-powered 4–20 mA sensor) and should be confirmed on bench before committing to a production build.

## Assumptions

- Battery: 2× Energizer L91 AA lithium, nominal 3.0 V, ~3000 mAh usable at low current and moderate temperatures.
- Usable energy: 3000 mAh × 3.0 V = 9000 mWh. For current-based math we use 3000 mAh directly since the device runs on the raw pack voltage.
- Region EU868, SF7 / DR5 for uplinks (typical after ADR convergence for nearby gateway), Class A, 9-byte payload, no confirmed uplinks.
- Default cadence: sample every 15 min, transmit on change + daily heartbeat.
- Realistic change-transmit rate for a slowly filling/draining tank: ~4 uplinks/day on average. Power budget is computed for both this realistic case and a worst-case "uplink every sample" scenario.

## Per-event current × time (estimates)

| Phase | Current | Duration | Charge (µA·s) |
|-------|--------:|---------:|--------------:|
| STOP2 sleep, RTC + LSE + backup domain | 1.6 µA | — | baseline |
| MCU active @ 4 MHz MSI (measure + eval) | 1.0 mA | 20 ms | 20 |
| TL-136 loop (4–20 mA) via switch, warm-up + read | 20 mA | 500 ms | 10 000 |
| VBAT divider sense | 3 µA | 20 ms | ~0 |
| LoRa TX @ 14 dBm, SF7, 9 B payload | 44 mA | 60 ms | 2 640 |
| LoRa RX1 window | 6 mA | 60 ms | 360 |
| LoRa RX2 window (skipped if RX1 succeeds; assume always opens) | 6 mA | 80 ms | 480 |
| Radio/MAC overhead, regulator settle | 5 mA | 20 ms | 100 |

**Per sample (no TX):** 10 020 µA·s ≈ 2.78 µA·h
**Per sample (with TX):** 10 020 + 3 580 ≈ 13 600 µA·s ≈ 3.78 µA·h

The TL-136 loop dominates per-sample cost. Lowering the warm-up window is the biggest single lever (see optimizations below).

## Sleep baseline

1.6 µA × 24 h = 38.4 µA·h/day.

## Daily totals

Samples per day at 15 min cadence = 96.

### Realistic case (4 uplinks/day)

- Sample cost (no TX) × 92 = 92 × 2.78 = **256 µA·h/day**
- Sample cost (with TX) × 4 = 4 × 3.78 = **15 µA·h/day**
- Sleep baseline = **38 µA·h/day**
- **Total ≈ 309 µA·h/day ≈ 12.9 µA average**

Battery life: 3000 mAh ÷ 0.309 mAh/day ≈ **9 700 days ≈ 26 years**.
That figure is clearly capacity-shelf-life-limited — real life will be **~10 years** (L91 shelf life at room temperature) rather than the math.

### Worst case (every sample transmitted, 96 uplinks/day)

- 96 × 3.78 = **363 µA·h/day**
- Sleep = **38 µA·h/day**
- **Total ≈ 401 µA·h/day ≈ 16.7 µA average**
- Battery life ≈ 7 500 days ≈ 20 years (again shelf-life limited).

### Aggressive cadence (every 5 min, realistic TX)

288 samples/day × 2.78 µA·h = 801 µA·h/day + 38 µA·h sleep ≈ **840 µA·h/day ≈ 35 µA average**
Battery life ≈ 3 500 days ≈ **~9 years** (shelf-life limited).

## Takeaways

- Sleep current of the Wio-E5 module (STOP2 + LSE) is well below the TL-136 loop measurement cost. **The dominant energy sink is the sensor warm-up, not the LoRa radio or the MCU.**
- REQ-100 (≤ 50 µA average) is met with ~3× margin at default cadence.
- Reducing TL-136 warm-up from 500 ms → 250 ms nearly halves the sampling budget. Validate on bench: measure settling of the shunt voltage after `LOOP_EN` rises and choose the minimum window that meets accuracy.
- If the future solar addon lands, switching to a Li-ion backup eliminates shelf-life as the limit and the device becomes effectively perpetual.

## Validation plan

1. Bench-measure sleep current with a µCurrent / Joulescope on the 3 V rail.
2. Bench-measure one full sample cycle and one full TX cycle; integrate to µA·h.
3. Compare to this document; update numbers and commit.
4. Run a 7-day burn-in with realistic water level changes; extrapolate.
