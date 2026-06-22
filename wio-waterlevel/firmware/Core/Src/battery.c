/* battery.c — VBAT sense + SoC lookup for 2× L91 primary cells. */
#include "battery.h"
#include "config.h"

extern void     platform_vbat_sense_enable(bool on);
extern uint32_t platform_adc_read_mv(uint32_t channel);
extern void     platform_delay_ms(uint32_t ms);

#define ADC_CH_VBAT 6
#define DIVIDER_RATIO_NUM 2     /* VBAT * 1/2 on pin */
#define DIVIDER_RATIO_DEN 1

/* Rough L91 (2-cell series) discharge curve at ~20 µA load, 20 °C.
 * { mV_pack, pct }, descending. */
static const struct { uint16_t mV; uint8_t pct; } L91_2S_CURVE[] = {
    { 3300, 100 },
    { 3200,  95 },
    { 3100,  80 },
    { 3000,  60 },
    { 2900,  35 },
    { 2800,  15 },
    { 2700,   5 },
    { 2500,   0 },
};

static uint8_t soc_from_mv(uint16_t mV)
{
    if (mV >= L91_2S_CURVE[0].mV) return 100;
    for (unsigned i = 1; i < sizeof(L91_2S_CURVE)/sizeof(L91_2S_CURVE[0]); ++i) {
        if (mV >= L91_2S_CURVE[i].mV) {
            /* linear interp between i-1 and i */
            uint16_t mv_hi = L91_2S_CURVE[i-1].mV;
            uint16_t mv_lo = L91_2S_CURVE[i].mV;
            uint8_t  pc_hi = L91_2S_CURVE[i-1].pct;
            uint8_t  pc_lo = L91_2S_CURVE[i].pct;
            return (uint8_t)(pc_lo + ((uint32_t)(mV - mv_lo) * (pc_hi - pc_lo)) / (mv_hi - mv_lo));
        }
    }
    return 0;
}

void battery_init(void)
{
    platform_vbat_sense_enable(false);
}

void battery_measure(battery_sample_t *out)
{
    platform_vbat_sense_enable(true);
    platform_delay_ms(2);
    uint32_t pin_mV = platform_adc_read_mv(ADC_CH_VBAT);
    platform_vbat_sense_enable(false);

    uint32_t vbat_mV = pin_mV * DIVIDER_RATIO_NUM / DIVIDER_RATIO_DEN;
    if (vbat_mV > 0xFFFFU) vbat_mV = 0xFFFFU;
    out->mV  = (uint16_t)vbat_mV;
    out->pct = soc_from_mv(out->mV);
}
