# Firmware skeleton

This directory is a **skeleton**, not a buildable project yet. It captures the module boundaries and logic the spec calls for, so that when you open STM32CubeIDE and run CubeMX against the Wio-E5 you can drop these files into the generated `Core/Src` and `Core/Inc`.

## To bring up a buildable project

1. In CubeMX, create a project for **STM32WLE5JCUx**, Wio-E5 module, LSE on, TCXO on, MSI as SYSCLK for low power.
2. Enable **LoRaWAN_End_Node** middleware (STM32CubeWL package) — this generates `lora_app.c/.h` and the `LmHandler` glue.
3. Configure peripherals:
   - RTC with wakeup + alarm
   - LPTIM1 for short blocking delays
   - ADC1 on PA0 (TL-136) and PA1 (VBAT/2)
   - GPIO PB2 `LOOP_EN`, PB3 `VBAT_SENSE_EN` (push-pull, start low)
4. Generate code. Merge these files into `Core/Src` and `Core/Inc`, replacing the stubbed `platform_*` externs in `sensor.c`, `battery.c`, `persist.c`, `state_machine.c` with real HAL calls.
5. Point `lorawan_glue.c` at `LmHandlerSend` / `LmHandlerJoin` / `OnRxData` callback.
6. Provision DevEUI/AppEUI/AppKey in a gitignored `secrets.h` (REQ-105).

## What's here

| File | Purpose |
|------|---------|
| `Core/Inc/config.h` | Compile-time defaults |
| `Core/Inc/sensor.h` + `Src/sensor.c` | TL-136 loop measurement |
| `Core/Inc/battery.h` + `Src/battery.c` | VBAT sense + SoC lookup |
| `Core/Inc/payload.h` + `Src/payload.c` | Uplink/downlink codec |
| `Core/Inc/persist.h` + `Src/persist.c` | Backup-register persistence |
| `Core/Inc/state_machine.h` + `Src/state_machine.c` | Sample→Evaluate→Transmit loop |
| `Core/Inc/lorawan_glue.h` + `Src/lorawan_glue.c` | LoRaMAC wrapper |
| `Core/Src/main.c` | Entry point skeleton |
