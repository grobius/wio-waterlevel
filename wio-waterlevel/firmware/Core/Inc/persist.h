/* persist.h — RTC backup-register wrappers (REQ-102) */
#ifndef PERSIST_H
#define PERSIST_H
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint16_t last_tx_level_mm;
    uint16_t last_tx_battery_mV;
    uint32_t last_tx_epoch_s;
    uint32_t sample_period_s;
    uint32_t heartbeat_period_s;
    uint16_t delta_threshold_mm;
} persisted_state_t;

void persist_init(void);                    /* detects cold boot, seeds defaults */
bool persist_is_cold_boot(void);
void persist_load(persisted_state_t *out);
void persist_store(const persisted_state_t *in);

#endif
