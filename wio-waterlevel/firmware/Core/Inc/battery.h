/* battery.h — VBAT sense + SoC lookup (REQ-003) */
#ifndef BATTERY_H
#define BATTERY_H
#include <stdint.h>
#include <stdbool.h>   /* battery.c declares platform hooks taking bool */

typedef struct {
    uint16_t mV;
    uint8_t  pct;
} battery_sample_t;

void battery_init(void);
void battery_measure(battery_sample_t *out);

#endif
