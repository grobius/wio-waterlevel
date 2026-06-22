# Hardware

Schematics, BOM, and wiring notes for the Wio-E5 Water Level Monitor.

Status: **not yet started** — this directory is a placeholder for Milestone 1
(hardware bring-up, see `../docs/backlog.md`).

Planned contents:

- `schematic.pdf` — Wio-E5 Dev Kit + P-MOSFET high-side loop switch + 150 Ω
  ±0.1 % shunt + switched VBAT divider (REQ-200…REQ-203).
- `bom.csv` — bill of materials, including reserved footprints for the future
  solar + Li-ion charger (CN3791 / BQ25570) and battery OR-ing network (REQ-204).
- `wiring.md` — breadboard pinout used for T-100/T-101 bench bring-up.

Component datasheets (LoRa-E5 module/dev board, STM32WLE5JC) live in the
top-level `../../Hardware Specs/` folder.
