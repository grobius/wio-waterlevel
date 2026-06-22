/* sensor.h — TL-136 4-20 mA loop measurement (REQ-001, REQ-002) */
#ifndef SENSOR_H
#define SENSOR_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint16_t level_mm;      /* 0..TANK_RANGE_MM */
    uint16_t current_uA;    /* raw current for diagnostics */
    bool     fault;         /* out of 3.5–20.5 mA window */
} sensor_sample_t;

void  sensor_init(void);
bool  sensor_measure(sensor_sample_t *out);

#endif
