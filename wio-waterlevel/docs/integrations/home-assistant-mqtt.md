# Home Assistant integration via MQTT

The device speaks LoRaWAN. A LoRaWAN Network Server (LNS) decodes uplinks and publishes them to MQTT. Home Assistant picks them up via its MQTT auto-discovery feature.

## Topology

```
device ──LoRa──► gateway ──► LNS (TTN / ChirpStack / Helium)
                                │
                                │ decoder (JS) converts 9-byte payload → JSON
                                │
                                ▼
                           MQTT broker  ◄──  Home Assistant (MQTT integration)
```

## Payload decoder (TTN / ChirpStack JavaScript)

The payload carries `level_mm` only; the percentage (REQ-002) is derived here
from the tank range. Keep `TANK_RANGE_MM` in sync with `config.h` (the TL-136
variant — see requirements Q1).

```js
// Must match TANK_RANGE_MM in firmware/Core/Inc/config.h (TL-136 0–5 m variant).
var TANK_RANGE_MM = 5000;

function decodeUplink(input) {
  var b = input.bytes;
  if (b.length < 9 || b[0] !== 0x01) return { errors: ["bad payload"] };
  var flags = b[1];
  var level_mm = (b[2] << 8) | b[3];
  return {
    data: {
      version: b[0],
      heartbeat:   !!(flags & 0x01),
      sensor_fault:!!(flags & 0x02),
      boot:        !!(flags & 0x04),
      forced:      !!(flags & 0x08),
      level_mm:    level_mm,
      level_pct:   Math.round((level_mm / TANK_RANGE_MM) * 1000) / 10,  // 0.1 % resolution (REQ-002)
      battery_mV:  (b[4] << 8) | b[5],
      battery_pct: b[6],
      rssi_last_dl:(b[7] << 24) >> 24,   // sign-extend int8
      uptime_h:    b[8]
    }
  };
}
```

## MQTT topic layout

Let `<dev>` be the device ID (e.g. `wio-waterlevel-01`). The LNS/bridge should publish decoded JSON to:

```
waterlevel/<dev>/state
```

Example state payload:

```json
{
  "level_mm": 2143,
  "level_pct": 42.9,
  "battery_mV": 3015,
  "battery_pct": 87,
  "heartbeat": false,
  "sensor_fault": false,
  "rssi": -112,
  "uptime_h": 137
}
```

## Home Assistant auto-discovery

Publish these **retained** messages once per device (typically the bridge does this on first sight of a new device):

**Water level (mm):**

Topic: `homeassistant/sensor/<dev>/level_mm/config`

```json
{
  "name": "Water level",
  "unique_id": "<dev>_level_mm",
  "state_topic": "waterlevel/<dev>/state",
  "unit_of_measurement": "mm",
  "device_class": "distance",
  "state_class": "measurement",
  "value_template": "{{ value_json.level_mm }}",
  "availability_topic": "waterlevel/<dev>/availability",
  "device": {
    "identifiers": ["<dev>"],
    "name": "Wio-E5 Water Level",
    "manufacturer": "DIY",
    "model": "wio-waterlevel",
    "sw_version": "0.1.0"
  }
}
```

**Level (%):**

Topic: `homeassistant/sensor/<dev>/level_pct/config`

```json
{
  "name": "Water level %",
  "unique_id": "<dev>_level_pct",
  "state_topic": "waterlevel/<dev>/state",
  "unit_of_measurement": "%",
  "state_class": "measurement",
  "value_template": "{{ value_json.level_pct }}",
  "availability_topic": "waterlevel/<dev>/availability",
  "device": { "identifiers": ["<dev>"] }
}
```

**Battery voltage:**

Topic: `homeassistant/sensor/<dev>/battery_mV/config`

```json
{
  "name": "Battery voltage",
  "unique_id": "<dev>_battery_mV",
  "state_topic": "waterlevel/<dev>/state",
  "unit_of_measurement": "mV",
  "device_class": "voltage",
  "state_class": "measurement",
  "value_template": "{{ value_json.battery_mV }}",
  "device": { "identifiers": ["<dev>"] }
}
```

**Battery %:**

Topic: `homeassistant/sensor/<dev>/battery_pct/config`

```json
{
  "name": "Battery",
  "unique_id": "<dev>_battery_pct",
  "state_topic": "waterlevel/<dev>/state",
  "unit_of_measurement": "%",
  "device_class": "battery",
  "state_class": "measurement",
  "value_template": "{{ value_json.battery_pct }}",
  "device": { "identifiers": ["<dev>"] }
}
```

**Sensor fault (binary sensor):**

Topic: `homeassistant/binary_sensor/<dev>/fault/config`

```json
{
  "name": "Sensor fault",
  "unique_id": "<dev>_fault",
  "state_topic": "waterlevel/<dev>/state",
  "device_class": "problem",
  "value_template": "{{ 'ON' if value_json.sensor_fault else 'OFF' }}",
  "device": { "identifiers": ["<dev>"] }
}
```

## Force-uplink button (downlink)

If you want a Home Assistant button that triggers an immediate uplink, publish a command on a bridge-specific topic. With ChirpStack v4 the MQTT downlink topic is:

```
application/<app-id>/device/<dev-eui>/command/down
```

Payload:

```json
{
  "devEui": "<dev-eui>",
  "confirmed": false,
  "fPort": 10,
  "data": "BAAA"   // base64 of [0x04, 0x00, 0x00]  → command 4 = force_tx
}
```

Wire that up as a `mqtt.publish` service call behind a Home Assistant button helper.

### Other downlink commands

All commands are sent on `fPort` 10 as `[cmd, value_hi, value_lo]` (value is a
big-endian uint16). Units differ per command — see the table in
`docs/specs/firmware-architecture.md`. Out-of-range values are ignored.

All duration commands take **minutes** (values are stored internally as
seconds):

| Action | Bytes | base64 (`data`) |
|--------|-------|-----------------|
| Force uplink | `04 00 00` | `BAAA` |
| Cadence → 5 min | `01 00 05` | `AQAF` |
| Cadence → 15 min | `01 00 0F` | `AQAP` |
| Threshold → 25 mm | `02 00 19` | `AgAZ` |
| Heartbeat → 24 h (1440 min) | `03 05 A0` | `AwWg` |
| Heartbeat → 6 h (360 min) | `03 01 68` | `AwFo` |
| Reboot | `05 00 00` | `BQAA` |

> Both cadence and heartbeat are set in **minutes** — 24 h in seconds would not
> fit the 16-bit value field, so the protocol standardises on minutes.

## Availability (LoRaWAN-friendly)

Home Assistant will mark the entity `unavailable` if no message arrives for a long time. Because the heartbeat is 24 h, set the HA `expire_after` to e.g. 90000 seconds (25 h) on each sensor, or publish an explicit `online` message from the bridge after every uplink.
