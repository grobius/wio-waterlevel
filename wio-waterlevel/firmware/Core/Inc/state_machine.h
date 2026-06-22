/* state_machine.h — top-level app state machine (REQ-007/008/009) */
#ifndef STATE_MACHINE_H
#define STATE_MACHINE_H
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

typedef enum {
    APP_STATE_BOOT,
    APP_STATE_JOINING,
    APP_STATE_SLEEP,
    APP_STATE_MEASURE,
    APP_STATE_EVALUATE,
    APP_STATE_TRANSMIT,
    APP_STATE_RX_WAIT,
} app_state_t;

void sm_init(void);
void sm_on_sample_tick(void);        /* called from RTC alarm IRQ -> task.
                                      * The heartbeat is folded into this tick;
                                      * there is no separate heartbeat alarm. */
void sm_on_tx_done(bool ok);
/* Signature must match lorawan_downlink_cb_t in lorawan_glue.h (size_t len). */
void sm_on_downlink(uint8_t port, const uint8_t *data, size_t len, int8_t rssi);

#endif
