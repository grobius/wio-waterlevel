/* state_machine.c
 *
 * Implements the adaptive sample/evaluate/transmit loop from ADR-0003.
 * Requirements: REQ-006, REQ-007, REQ-008, REQ-009, REQ-010, REQ-102.
 *
 * This file is firmware skeleton — HAL/Cube glue calls are marked TODO.
 */

#include "state_machine.h"
#include "config.h"
#include "sensor.h"
#include "battery.h"
#include "payload.h"
#include "persist.h"
#include "lorawan_glue.h"

#include <stdlib.h>
#include <string.h>

static app_state_t   s_state;
static persisted_state_t s_cfg;
static uint32_t      s_boot_epoch_s;
static int8_t        s_last_rssi;
static bool          s_boot_tx_pending = true;
static bool          s_forced_tx_pending = false;

/* TODO: replace with HAL RTC read */
extern uint32_t platform_epoch_s(void);
extern uint32_t platform_uptime_s(void);
extern void     platform_schedule_alarm_s(uint32_t seconds_from_now);
extern void     platform_reboot(void);

static bool delta_exceeds_threshold(uint16_t now_mm, uint16_t last_mm, uint16_t threshold_mm)
{
    int32_t diff = (int32_t)now_mm - (int32_t)last_mm;
    if (diff < 0) diff = -diff;
    return diff > (int32_t)threshold_mm;
}

/* Returns true if the uplink was accepted by the MAC and last-tx state was
 * persisted. On a failed send, no state advances so the caller can retry on
 * the next tick (REQ-009: the boot uplink must not be silently dropped). */
static bool do_transmit(const sensor_sample_t *s, const battery_sample_t *b, uint8_t extra_flags)
{
    uplink_t up = {
        .level_mm     = s->level_mm,
        .battery_mV   = b->mV,
        .battery_pct  = b->pct,
        .rssi_last_dl = s_last_rssi,
        .uptime_h     = (uint8_t)((platform_uptime_s() / 3600U) > 255U ? 255U : (platform_uptime_s() / 3600U)),
        .flags        = extra_flags | (s->fault ? FLAG_SENSOR_FAULT : 0),
    };

    uint8_t buf[PAYLOAD_UPLINK_LEN];
    size_t n = payload_encode_uplink(&up, buf);

    if (lorawan_send(LORAWAN_APP_PORT, buf, n, LORAWAN_CONFIRMED_MSG)) {
        s_cfg.last_tx_level_mm   = s->level_mm;
        s_cfg.last_tx_battery_mV = b->mV;
        s_cfg.last_tx_epoch_s    = platform_epoch_s();
        persist_store(&s_cfg);
        s_state = APP_STATE_RX_WAIT;
        return true;
    }

    /* MAC rejected the send (busy/duty-cycle/not-joined). Stay pending. */
    s_state = APP_STATE_SLEEP;
    return false;
}

void sm_init(void)
{
    persist_init();
    persist_load(&s_cfg);

    if (s_cfg.sample_period_s == 0)    s_cfg.sample_period_s    = DEFAULT_SAMPLE_PERIOD_S;
    if (s_cfg.heartbeat_period_s == 0) s_cfg.heartbeat_period_s = DEFAULT_HEARTBEAT_PERIOD_S;
    if (s_cfg.delta_threshold_mm == 0) s_cfg.delta_threshold_mm = DEFAULT_DELTA_THRESHOLD_MM;

    s_state = APP_STATE_BOOT;
    s_boot_epoch_s = platform_epoch_s();
    s_boot_tx_pending = true;   /* REQ-009 */

    sensor_init();
    battery_init();

    s_state = APP_STATE_JOINING;
    lorawan_init(sm_on_downlink);
    lorawan_join();

    platform_schedule_alarm_s(s_cfg.sample_period_s);
}

void sm_on_sample_tick(void)
{
    if (!lorawan_is_joined()) {
        platform_schedule_alarm_s(s_cfg.sample_period_s);
        return;
    }

    s_state = APP_STATE_MEASURE;
    sensor_sample_t  s = {0};
    battery_sample_t b = {0};
    sensor_measure(&s);
    battery_measure(&b);

    s_state = APP_STATE_EVALUATE;

    uint32_t now = platform_epoch_s();
    bool heartbeat_due = (now - s_cfg.last_tx_epoch_s) >= s_cfg.heartbeat_period_s;
    bool delta_trip    = delta_exceeds_threshold(s.level_mm, s_cfg.last_tx_level_mm,
                                                  s_cfg.delta_threshold_mm);
    bool boot_tx       = s_boot_tx_pending;
    bool forced        = s_forced_tx_pending;

    if (delta_trip || heartbeat_due || boot_tx || forced) {
        uint8_t flags = 0;
        if (heartbeat_due) flags |= FLAG_HEARTBEAT;
        if (boot_tx)       flags |= FLAG_BOOT;
        if (forced)        flags |= FLAG_FORCED;

        s_state = APP_STATE_TRANSMIT;
        if (do_transmit(&s, &b, flags)) {
            /* Only clear one-shot flags once the uplink is actually away,
             * otherwise a failed boot/forced TX would be lost (REQ-009). */
            s_boot_tx_pending = false;
            s_forced_tx_pending = false;
        }
    } else {
        s_state = APP_STATE_SLEEP;
    }

    platform_schedule_alarm_s(s_cfg.sample_period_s);
}

/* NOTE: there is no separate heartbeat RTC alarm. The heartbeat is folded into
 * sm_on_sample_tick() via the (now - last_tx_epoch >= heartbeat_period) check,
 * so it costs no extra wake-ups. See docs/specs/firmware-architecture.md. */

void sm_on_tx_done(bool ok)
{
    (void)ok;   /* last-tx state was persisted when the MAC accepted the send. */
    s_state = APP_STATE_SLEEP;
}

void sm_on_downlink(uint8_t port, const uint8_t *data, size_t len, int8_t rssi)
{
    s_last_rssi = rssi;
    if (port != LORAWAN_APP_PORT) return;

    downlink_cmd_t cmd;
    uint16_t value;
    if (!payload_decode_downlink(data, len, &cmd, &value)) return;

    switch (cmd) {
    case CMD_SET_CADENCE:
        /* value is in MINUTES (5..60, REQ-006). Stored internally as seconds. */
        if (value >= 5 && value <= 60) {
            s_cfg.sample_period_s = (uint32_t)value * 60u;
            persist_store(&s_cfg);
        }
        break;
    case CMD_SET_THRESHOLD:
        /* 1..4095 mm: 0 would mean "transmit every sample" and also collides
         * with the cold-boot default sentinel; upper bound is the 12-bit
         * persisted field width (see persist.c). */
        if (value >= 1 && value <= 4095) {
            s_cfg.delta_threshold_mm = value;
            persist_store(&s_cfg);
        }
        break;
    case CMD_SET_HEARTBEAT:
        /* value is in MINUTES (the 16-bit downlink field cannot hold 24 h in
         * seconds). Accept 60..1440 min (1 h .. 24 h, REQ-008/REQ-010d). */
        if (value >= 60 && value <= 1440) {
            s_cfg.heartbeat_period_s = (uint32_t)value * 60u;
            persist_store(&s_cfg);
        }
        break;
    case CMD_FORCE_TX:
        s_forced_tx_pending = true;
        sm_on_sample_tick();
        break;
    case CMD_REBOOT:
        platform_reboot();
        break;
    default:
        break;
    }
}
