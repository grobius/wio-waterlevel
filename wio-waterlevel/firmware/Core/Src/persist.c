/* persist.c — RTC backup register persistence (REQ-102).
 * Stubbed: real code uses HAL_RTCEx_BKUPWrite / Read. */
#include "persist.h"
#include <string.h>

#define MAGIC 0xE514u

extern uint32_t platform_bkp_read(uint32_t reg);
extern void     platform_bkp_write(uint32_t reg, uint32_t value);

static bool s_cold_boot;

/* Detects cold boot via the magic register. On cold boot it clears the
 * remaining registers to 0; the runtime defaults (config.h) are then applied
 * by sm_init(), which treats a zeroed config field as "unset". */
void persist_init(void)
{
    s_cold_boot = (platform_bkp_read(0) != MAGIC);
    if (s_cold_boot) {
        platform_bkp_write(0, MAGIC);
        for (uint32_t r = 1; r < 8; ++r) platform_bkp_write(r, 0);
    }
}

bool persist_is_cold_boot(void) { return s_cold_boot; }

void persist_load(persisted_state_t *out)
{
    memset(out, 0, sizeof(*out));
    uint32_t w1 = platform_bkp_read(1);
    uint32_t w2 = platform_bkp_read(2);
    out->last_tx_level_mm   = (uint16_t)(w1 & 0xFFFF);
    out->last_tx_battery_mV = (uint16_t)(w2 & 0xFFFF);
    out->last_tx_epoch_s    = platform_bkp_read(3);
    /* BKP4: cadence + threshold packed (both kept in native units so downlink
     * granularity is preserved); BKP6: heartbeat in seconds (needs >16 bits). */
    uint32_t cfg            = platform_bkp_read(4);
    out->sample_period_s    = (cfg & 0xFFF);                     /* seconds (<=3600) */
    out->delta_threshold_mm = (uint16_t)((cfg >> 12) & 0xFFF);   /* mm */
    out->heartbeat_period_s = platform_bkp_read(6);             /* seconds */
}

void persist_store(const persisted_state_t *in)
{
    platform_bkp_write(1, in->last_tx_level_mm);
    platform_bkp_write(2, in->last_tx_battery_mV);
    platform_bkp_write(3, in->last_tx_epoch_s);
    uint32_t cfg = (in->sample_period_s & 0xFFF)                 /* seconds (<=3600) */
                 | ((uint32_t)(in->delta_threshold_mm & 0xFFF) << 12);
    platform_bkp_write(4, cfg);
    platform_bkp_write(6, in->heartbeat_period_s);             /* seconds */
}
