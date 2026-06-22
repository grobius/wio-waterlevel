/* payload.h — uplink/downlink codec (REQ-103) */
#ifndef PAYLOAD_H
#define PAYLOAD_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#define PAYLOAD_VERSION 0x01
#define PAYLOAD_UPLINK_LEN 9

enum {
    FLAG_HEARTBEAT    = 1u << 0,
    FLAG_SENSOR_FAULT = 1u << 1,
    FLAG_BOOT         = 1u << 2,
    FLAG_FORCED       = 1u << 3,
};

typedef struct {
    uint16_t level_mm;
    uint16_t battery_mV;
    uint8_t  battery_pct;
    int8_t   rssi_last_dl;
    uint8_t  uptime_h;
    uint8_t  flags;
} uplink_t;

typedef enum {
    CMD_NONE          = 0,
    CMD_SET_CADENCE   = 1,   /* value = minutes (5..60)       */
    CMD_SET_THRESHOLD = 2,   /* value = mm      (1..4095)     */
    CMD_SET_HEARTBEAT = 3,   /* value = minutes (60..1440)    */
    CMD_FORCE_TX      = 4,   /* value ignored                */
    CMD_REBOOT        = 5,   /* value ignored                */
} downlink_cmd_t;

size_t payload_encode_uplink(const uplink_t *in, uint8_t buf[PAYLOAD_UPLINK_LEN]);
bool   payload_decode_downlink(const uint8_t *buf, size_t len,
                               downlink_cmd_t *cmd, uint16_t *value);

#endif
