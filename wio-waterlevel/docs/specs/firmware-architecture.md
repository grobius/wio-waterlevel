# Firmware Architecture

## Target

- MCU: STM32WLE5JCU6 (Cortex-M4 @ up to 48 MHz, integrated sub-GHz LoRa radio)
- Toolchain: STM32CubeIDE / CubeMX, HAL + LoRaWAN middleware (STM32CubeWL)
- LoRaWAN stack: Semtech LoRa-MAC-node via Cube package, Class A, OTAA
- RTOS: none (bare-metal super-loop + sequencer), to minimize RAM and current

## Execution model

A cooperative sequencer (`UTIL_SEQ_*` from CubeWL) runs tasks from main context.
All waits use `HAL_PWR_EnterSTOPMode(PWR_STOP2)`; wake sources are the RTC alarm, LPTIM, and the radio.

```
reset
  ├── HAL_Init / SystemClock (MSI 4 MHz for low power)
  ├── RTC (LSE) init, load last_tx state from backup registers
  ├── LoRaWAN MAC init, OTAA join
  ├── first measurement + forced uplink
  └── main loop:
        ├── schedule next SAMPLE_TASK at T_sample
        │     (heartbeat is evaluated inside SAMPLE_TASK — no separate alarm)
        └── enter STOP2
```

## State machine

```
          ┌────────────┐
          │   SLEEP    │◄──────────────────┐
          └─────┬──────┘                   │
         RTC alarm (sample)                │
                ▼                          │
          ┌────────────┐                   │
          │  MEASURE   │                   │
          └─────┬──────┘                   │
                ▼                          │
          ┌────────────┐                   │
          │  EVALUATE  │                   │
          └─────┬──────┘                   │
   |Δlevel|<thr AND                        │
   now < last_tx + heartbeat?              │
                │ yes                      │
                └──────────────────────────┤ (no tx, back to sleep)
                │ no                       │
                ▼                          │
          ┌────────────┐                   │
          │  TRANSMIT  │── uplink ─────────┤
          └─────┬──────┘                   │
                ▼                          │
          ┌────────────┐                   │
          │  RX WINDOW │── downlink? ──────┘
          └────────────┘
```

## Tasks

| Task | Trigger | Priority | Description |
|------|---------|----------|-------------|
| `SAMPLE_TASK` | RTC alarm every `T_sample` | normal | Power loop, ADC, battery sense, evaluate, and transmit if needed |
| `TX_TASK` | EVALUATE result | normal | Encode payload, request LoRaMAC TX |
| `DOWNLINK_TASK` | RX window completes with data | high | Apply new config, persist to backup regs |
| `JOIN_TASK` | On boot / join loss | high | OTAA join with backoff |

> **Heartbeat:** there is no separate heartbeat RTC alarm. The heartbeat is
> folded into `SAMPLE_TASK` — on every sample, EVALUATE forces a transmit when
> `now - last_tx_epoch >= T_heartbeat`. This avoids a second wake source while
> still guaranteeing the ≤ 24 h heartbeat (REQ-008), since `T_sample`
> (≤ 60 min) is always shorter than `T_heartbeat`.

## Payload format (LoRaWAN uplink, port 10)

Compact binary, 9 bytes, fits DR0 in all regions (REQ-103).

| Offset | Size | Field | Encoding |
|-------:|-----:|-------|----------|
| 0 | 1 | `version` | `0x01` |
| 1 | 1 | `flags` | bit0=heartbeat, bit1=sensor_fault, bit2=boot, bit3=forced |
| 2 | 2 | `level_mm` | uint16 big-endian, 0–65535 mm |
| 4 | 2 | `battery_mV` | uint16 big-endian |
| 6 | 1 | `battery_pct` | uint8 0–100 |
| 7 | 1 | `rssi_last_dl` | int8, dBm (0 if unknown) |
| 8 | 1 | `uptime_h` | uint8, saturates at 255 |

Downlink on port 10:

| Offset | Size | Field |
|-------:|-----:|-------|
| 0 | 1 | command (1=set_cadence, 2=set_threshold, 3=set_heartbeat, 4=force_tx, 5=reboot) |
| 1 | 2 | value (uint16 big-endian; units depend on command, see below) |

Per-command `value` units and accepted ranges (out-of-range values are ignored):

| Command | Units | Range | Notes |
|---------|-------|-------|-------|
| `set_cadence` (1) | minutes | 5–60 | REQ-006 |
| `set_threshold` (2) | mm | 1–4095 | 12-bit persisted field |
| `set_heartbeat` (3) | minutes | 60–1440 | 1–24 h (REQ-008/REQ-010d) |

All duration commands use **minutes** for consistency; seconds would not fit a
24 h heartbeat in the 16-bit value field. Values are stored internally as
seconds.
| `force_tx` (4) | — | — | value ignored |
| `reboot` (5) | — | — | value ignored |

## Non-volatile state (RTC backup registers)

- `BKP0`: magic `0xE514` (detect cold-boot)
- `BKP1`: last transmitted `level_mm`
- `BKP2`: last transmitted `battery_mV`
- `BKP3`: `last_tx_epoch_s` (low 32 bits)
- `BKP4`: packed config — `sample_period_s` (bits 0–11, ≤ 3600) + `delta_threshold_mm` (bits 12–23)
- `BKP5`: LoRaMAC join state hint (optional; for fast rejoin)
- `BKP6`: `heartbeat_period_s` (full 32 bits — values up to 86400 s do not fit alongside the packed config)

Backup registers survive STOP2/STANDBY and VBAT. They are lost on POR without VBAT — so on cold boot the device transmits immediately (REQ-009).

## Configurability (build-time)

`config.h`:

```c
#define DEFAULT_SAMPLE_PERIOD_S      (15 * 60)
#define DEFAULT_HEARTBEAT_PERIOD_S   (24 * 3600)
#define DEFAULT_DELTA_THRESHOLD_MM   10
#define DEFAULT_DELTA_THRESHOLD_PCT  1
#define TANK_RANGE_MM                5000   /* TL-136 0–5 m variant */
#define SHUNT_OHMS                   150
#define BATTERY_CHEMISTRY_LI_PRIMARY 1      /* toggle for future Li-ion */
```

## Module layout

```
firmware/Core/
├── Inc/
│   ├── config.h           — compile-time defaults
│   ├── sensor.h           — TL-136 loop measurement API
│   ├── battery.h          — VBAT measurement + SoC lookup
│   ├── payload.h          — pack/unpack uplink/downlink
│   ├── persist.h          — backup register wrappers
│   ├── state_machine.h    — SM entry points
│   └── lorawan_glue.h     — thin wrapper around CubeWL LoRaMAC
└── Src/
    ├── main.c
    ├── sensor.c
    ├── battery.c
    ├── payload.c
    ├── persist.c
    ├── state_machine.c
    └── lorawan_glue.c
```
