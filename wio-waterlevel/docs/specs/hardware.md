# Hardware Specification

## Bill of materials (reference)

| # | Part | Notes |
|---|------|-------|
| 1 | Seeed Wio-E5 Dev Kit (STM32WLE5JC) | Main MCU + LoRa radio, integrated TCXO |
| 2 | TL-136 4–20 mA water level sensor | Submersible hydrostatic; range per deployment |
| 3 | 150 Ω 0.1 % 25 ppm/°C shunt | Current-to-voltage for ADC input |
| 4 | P-MOSFET high-side switch (e.g. DMP2170U) + gate driver NPN | Loop power gate, GPIO-controlled |
| 5 | TVS diode across loop input | ESD / surge protection |
| 6 | 2× AA lithium holder (Energizer L91 recommended) | ~3000 mAh usable @ low current |
| 7 | LDO: TPS7A0230 (Iq ≈ 25 nA) or direct supply | Only if regulation required |
| 8 | Resistor divider 1 MΩ / 1 MΩ with MOSFET enable | Battery sense, switched |
| 9 | 100 nF + 10 µF decoupling on ADC node | Anti-alias / droop mitigation |
| 10 | Optional: footprint for CN3791 solar charger + Li-ion holder | Future addon (REQ-204) |

## Signal map (proposed)

| STM32 pin | Function | Notes |
|-----------|----------|-------|
| PA0 (ADC_IN5) | TL-136 shunt voltage | 0.6–3.0 V at 4–20 mA across 150 Ω |
| PA1 (ADC_IN6) | VBAT/2 via divider | Enabled during measurement only |
| PB2 | `LOOP_EN` | High = loop powered |
| PB3 | `VBAT_SENSE_EN` | High = divider enabled |
| PA9/PA10 | UART1 TX/RX (debug) | Only populated on dev units |
| SWD | Programming / debug | |

## TL-136 loop wiring

```
  VBAT ──┬── [P-MOSFET S]──D── TL-136 (+)
         │        │G
         │    [LOOP_EN via level shifter]
         │
         │                      TL-136 (−) ──┬── 150 Ω shunt ──── GND
         │                                   └── PA0 (ADC)
        TVS                                   
```

Settling time after `LOOP_EN` assertion: ≈ 200–500 ms (TL-136 warm-up). Measurement window is gated by a timer to bound active current.

## Measurement sequence (firmware-visible)

1. `LOOP_EN = 1`, `VBAT_SENSE_EN = 1`.
2. Sleep (STOP2) for 500 ms using LPTIM.
3. Oversample ADC (16×) on PA0 and PA1.
4. `LOOP_EN = 0`, `VBAT_SENSE_EN = 0`.
5. Convert: `mA = Vshunt / 150`, `level_mm = (mA − 4) / 16 × tank_range_mm`.
6. Clamp/validate; if out of range flag `SENSOR_FAULT`.

## Future solar addon

- Reserve a JST-PH solar input (6 V, 500 mA panel class).
- Reserve footprint for CN3791 MPPT charger + TP4056 backup charger.
- Add battery-OR-ing (ideal diode) between primary AA pack and Li-ion so the firmware sees a single `VBAT` node.
- Firmware exposes raw `battery_mV`; SoC lookup table is swapped at build time via a `BATTERY_CHEMISTRY` flag.
