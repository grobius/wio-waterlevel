# Requirements

Each requirement has a stable ID (`REQ-xxx`). IDs are referenced from code comments, commit messages, and test cases.

## Functional

- **REQ-001** The device SHALL measure water level using a TL-136 4–20 mA sensor.
- **REQ-002** The device SHALL report water level as a distance in millimeters and as a percentage of a configurable tank range.
- **REQ-003** The device SHALL report battery state: voltage (mV) and estimated state-of-charge (%).
- **REQ-004** The device SHALL transmit telemetry over LoRaWAN Class A.
- **REQ-005** Telemetry SHALL be made available in Home Assistant via an MQTT bridge using MQTT auto-discovery.
- **REQ-006** Sampling cadence SHALL default to every 15 minutes and be configurable (5–60 min) via a downlink.
- **REQ-007** The device SHALL transmit only when the latest measurement differs from the last transmitted measurement by more than a configurable threshold (default 10 mm or 1 % of tank range, whichever is larger).
- **REQ-008** Regardless of REQ-007, the device SHALL transmit a heartbeat with battery status at least once every 24 h.
- **REQ-009** The device SHALL transmit immediately on boot and after every configuration change.
- **REQ-010** A downlink SHALL allow an operator to (a) force an immediate uplink, (b) change sample cadence, (c) change the change-detection threshold, (d) change the heartbeat interval.

## Non-functional

- **REQ-100** Average current consumption SHALL be ≤ 50 µA at default cadence (target; validated by `power-budget.md`).
- **REQ-101** The firmware SHALL survive brown-out and resume normal operation without operator intervention.
- **REQ-102** The firmware SHALL store the last transmitted measurement in non-volatile memory (RTC backup registers or internal flash) so that REQ-007 survives reset.
- **REQ-103** Telemetry payloads SHALL fit in LoRaWAN DR0 (≤ 11 bytes application payload) to maximize range and minimize airtime.
- **REQ-104** All time-keeping SHALL use the STM32WL internal RTC with LSE.
- **REQ-105** No secrets (DevEUI, AppKey) SHALL be committed to the repository; provisioning is via a `secrets.h` that is `.gitignore`d, or via a separate provisioning tool.

## Hardware

- **REQ-200** The device SHALL be powered from a battery pack (2× AA lithium primary, 3.0–3.6 V nominal) through a low-quiescent LDO or direct supply.
- **REQ-201** The TL-136 loop SHALL be powered through a high-side switch (P-MOSFET or load switch) that is OFF except during measurement windows.
- **REQ-202** A 150 Ω ±0.1 % shunt converts 4–20 mA to 0.6–3.0 V for the STM32 ADC.
- **REQ-203** Battery voltage SHALL be measured via a switched resistor divider (divider enabled only during measurement).
- **REQ-204** The design SHALL reserve footprints for a future solar + Li-ion charger (e.g. CN3791 or BQ25570) and a battery selector/OR-ing network — firmware MUST NOT need changes when solar is added (REQ-205).
- **REQ-205** Battery reporting SHALL expose `battery_mV` as a raw value; SoC calculation SHALL be a table lookup so it can later be swapped for a Li-ion curve without firmware rewrites.

## Open questions / suggestions for the user

- **Q1** Confirm TL-136 variant: standard TL-136 is a submersible 4–20 mA hydrostatic sensor with configurable range (e.g. 0–5 m, 0–10 m). Which range will you deploy? This sets the mm/mA scaling constant.
- **Q2** Enclosure IP rating — is this outdoor/in-tank? If outdoor, add a condensation guard requirement and specify operating temperature range (e.g. −20 … +60 °C).
- **Q3** Do you want tamper/tilt detection? A free MEMS accelerometer interrupt line can wake the MCU if the device is moved.
- **Q4** Would a local alarm (e.g. dry-tank or overflow LED/buzzer) be valuable, or is HA-side alerting enough?
- **Q5** Do you want OTA firmware updates over LoRaWAN (FUOTA)? Adds complexity but is high-value for deployed devices.
- **Q6** Region: EU868, US915, AS923? This affects the LoRaWAN regional parameters and the max payload at DR0.
- **Q7** Network: Are you using The Things Network, Helium, or a private ChirpStack? This affects provisioning and the MQTT bridge recipe.
