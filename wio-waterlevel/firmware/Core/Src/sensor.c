/* sensor.c — TL-136 loop measurement (ADR-0002).
 * HAL calls are stubbed — replace with CubeMX-generated code. */
#include "sensor.h"
#include "config.h"

/* TODO platform hooks */
extern void     platform_loop_power(bool on);
extern void     platform_vref_enable(bool on);
extern uint32_t platform_adc_read_mv(uint32_t channel);  /* returns mV at pin */
extern void     platform_delay_ms(uint32_t ms);

#define ADC_CH_LOOP 5
#define MIN_CURRENT_UA  3500U
#define MAX_CURRENT_UA 20500U

void sensor_init(void)
{
    platform_loop_power(false);
}

bool sensor_measure(sensor_sample_t *out)
{
    platform_loop_power(true);
    platform_vref_enable(true);
    platform_delay_ms(LOOP_WARMUP_MS);

    uint64_t acc = 0;
    for (uint32_t i = 0; i < ADC_OVERSAMPLE; ++i) {
        acc += platform_adc_read_mv(ADC_CH_LOOP);
    }
    uint32_t v_mV = (uint32_t)(acc / ADC_OVERSAMPLE);

    platform_loop_power(false);
    platform_vref_enable(false);

    /* I(µA) = V(mV) * 1000 / R(Ω) */
    uint32_t i_uA = (v_mV * 1000U) / SHUNT_OHMS;
    out->current_uA = (uint16_t)(i_uA > 0xFFFFU ? 0xFFFFU : i_uA);

    if (i_uA < MIN_CURRENT_UA || i_uA > MAX_CURRENT_UA) {
        out->fault = true;
        out->level_mm = 0;
        return false;
    }
    out->fault = false;

    /* 4 mA -> 0 mm, 20 mA -> TANK_RANGE_MM */
    uint32_t span_uA = 16000U;     /* 20 - 4 mA */
    uint32_t mm = ((i_uA - 4000U) * TANK_RANGE_MM) / span_uA;
    if (mm > TANK_RANGE_MM) mm = TANK_RANGE_MM;
    out->level_mm = (uint16_t)mm;
    return true;
}
