#include "payload.h"

size_t payload_encode_uplink(const uplink_t *in, uint8_t buf[PAYLOAD_UPLINK_LEN])
{
    buf[0] = PAYLOAD_VERSION;
    buf[1] = in->flags;
    buf[2] = (uint8_t)(in->level_mm >> 8);
    buf[3] = (uint8_t)(in->level_mm & 0xFF);
    buf[4] = (uint8_t)(in->battery_mV >> 8);
    buf[5] = (uint8_t)(in->battery_mV & 0xFF);
    buf[6] = in->battery_pct;
    buf[7] = (uint8_t)in->rssi_last_dl;
    buf[8] = in->uptime_h;
    return PAYLOAD_UPLINK_LEN;
}

bool payload_decode_downlink(const uint8_t *buf, size_t len,
                             downlink_cmd_t *cmd, uint16_t *value)
{
    if (len < 3) return false;
    *cmd   = (downlink_cmd_t)buf[0];
    *value = ((uint16_t)buf[1] << 8) | buf[2];
    switch (*cmd) {
    case CMD_SET_CADENCE:
    case CMD_SET_THRESHOLD:
    case CMD_SET_HEARTBEAT:
    case CMD_FORCE_TX:
    case CMD_REBOOT:
        return true;
    default:
        return false;
    }
}
