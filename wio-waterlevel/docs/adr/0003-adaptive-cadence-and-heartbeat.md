# ADR-0003: Adaptive reporting with change-detection and 24 h heartbeat

- Status: Accepted
- Date: 2026-04-14

## Context

The user wants frequent enough sampling to catch events but no wasted airtime or battery on unchanged readings. REQ-006/007/008 capture this.

## Decision

- Sample every **15 minutes** by default.
- Transmit only if |level − last_tx_level| > threshold (default 10 mm or 1 %) **or** if 24 h have passed since the last uplink.
- Persist `last_tx_level`, `last_tx_battery`, `last_tx_epoch` in RTC backup registers so suppression survives reset.
- Sample cadence, threshold, and heartbeat interval are all downlink-configurable.

## Consequences

- Typical uplinks/day on a slow tank: a handful. Realistic power budget of ~13 µA average.
- Operator can trade responsiveness for battery life in the field without a firmware flash.
- A faulty sensor that jitters around the threshold could cause bursts of uplinks — mitigation: debounce by requiring two consecutive samples past the threshold.

## Alternatives considered

- **Fixed 1 h cadence.** Simpler, higher power, coarser responsiveness.
- **Fixed 24 h cadence.** Lowest power, but would miss leak or fill events for up to a day.
