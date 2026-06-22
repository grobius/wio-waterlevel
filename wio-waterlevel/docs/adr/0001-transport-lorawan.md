# ADR-0001: Use LoRaWAN Class A as the telemetry transport

- Status: Accepted
- Date: 2026-04-14

## Context

The device is battery-powered, deployed near a water tank that may be far from Wi-Fi coverage, and must run for years on primary cells. It also needs to reach Home Assistant.

## Decision

Use **LoRaWAN Class A** via the Wio-E5's integrated sub-GHz radio, OTAA-joined to a network of the user's choice (TTN, Helium, or private ChirpStack). A gateway-side integration forwards decoded uplinks to **MQTT**, where Home Assistant picks them up via auto-discovery.

## Consequences

- Range: kilometers line-of-sight, good indoor penetration at SF7–SF9.
- Power: tens of µA average. Meets REQ-100 comfortably.
- Bandwidth: severely limited; payload must fit DR0 (REQ-103). Accepted.
- Requires a LoRaWAN gateway within range. The user is responsible for this — documented in `docs/integrations/home-assistant-mqtt.md`.
- Provisioning (DevEUI/AppKey) is per-device and must not be committed (REQ-105).

## Alternatives considered

- **Wi-Fi MQTT via companion ESP32.** Rejected: the Wio-E5 has no Wi-Fi and an ESP32 raises average current by two orders of magnitude.
- **BLE to an HA bridge.** Rejected: range is insufficient for outdoor tank monitoring and the user already indicated LoRaWAN.
- **NB-IoT / LTE-M.** Not available on this hardware.
