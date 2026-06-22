/* lorawan_glue.h — thin wrapper around STM32CubeWL LoRaMAC middleware */
#ifndef LORAWAN_GLUE_H
#define LORAWAN_GLUE_H
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

typedef void (*lorawan_downlink_cb_t)(uint8_t port, const uint8_t *data, size_t len, int8_t rssi);

void lorawan_init(lorawan_downlink_cb_t cb);
void lorawan_join(void);                 /* OTAA, non-blocking */
bool lorawan_is_joined(void);
bool lorawan_send(uint8_t port, const uint8_t *data, size_t len, bool confirmed);

#endif
