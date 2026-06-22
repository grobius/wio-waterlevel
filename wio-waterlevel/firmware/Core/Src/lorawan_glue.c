/* lorawan_glue.c — thin wrapper over STM32CubeWL LoRaWAN middleware.
 * This file is a placeholder: in a real project, CubeMX generates
 * lora_app.c / lora_app.h and the glue lives there. The intent is that
 * state_machine.c never touches LoRaMAC types directly. */
#include "lorawan_glue.h"
#include "config.h"

static lorawan_downlink_cb_t s_cb;
static bool s_joined;

/* TODO: hook these into LmHandlerSend / LmHandlerJoin in the Cube middleware. */

void lorawan_init(lorawan_downlink_cb_t cb)
{
    s_cb = cb;
    s_joined = false;
    /* LmHandlerInit(...); LmHandlerConfigure(...); */
}

void lorawan_join(void)
{
    /* LmHandlerJoin(ACTIVATION_TYPE_OTAA, true); */
}

bool lorawan_is_joined(void)
{
    return s_joined;
}

bool lorawan_send(uint8_t port, const uint8_t *data, size_t len, bool confirmed)
{
    (void)port; (void)data; (void)len; (void)confirmed;
    /* LmHandlerAppData_t app = { .Port = port, .BufferSize = len, .Buffer = (uint8_t*)data };
     * return LmHandlerSend(&app, confirmed ? LORAMAC_HANDLER_CONFIRMED_MSG : LORAMAC_HANDLER_UNCONFIRMED_MSG, false) == LORAMAC_HANDLER_SUCCESS; */
    return true;
}

/* Called from LmHandler OnRxData callback: */
void lorawan_glue_on_rx(uint8_t port, const uint8_t *data, size_t len, int8_t rssi)
{
    if (s_cb) s_cb(port, data, len, rssi);
}

void lorawan_glue_on_join(bool ok)
{
    s_joined = ok;
}
