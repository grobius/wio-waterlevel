/* config.h — compile-time defaults (see REQ-006/007/008) */
#ifndef CONFIG_H
#define CONFIG_H

#define FW_VERSION_MAJOR            0
#define FW_VERSION_MINOR            1
#define FW_VERSION_PATCH            0

/* Cadence defaults — overridable by downlink (REQ-010) */
#define DEFAULT_SAMPLE_PERIOD_S     (15U * 60U)      /* 15 min */
#define DEFAULT_HEARTBEAT_PERIOD_S  (24U * 3600U)    /* 24 h  */
#define DEFAULT_DELTA_THRESHOLD_MM  10U              /* 10 mm */
#define DEFAULT_DELTA_THRESHOLD_PCT 1U               /* 1 %   */

/* TL-136 */
#define TANK_RANGE_MM               5000U            /* 0–5 m variant */
#define SHUNT_OHMS                  150U
#define LOOP_WARMUP_MS              500U
#define ADC_OVERSAMPLE              16U

/* Battery */
#define BATTERY_CHEMISTRY_LI_PRIMARY 1               /* 2× L91 */

/* LoRaWAN */
#define LORAWAN_APP_PORT            10U
#define LORAWAN_CLASS               CLASS_A
#define LORAWAN_ADR_ON              1
#define LORAWAN_CONFIRMED_MSG       0

#endif /* CONFIG_H */
