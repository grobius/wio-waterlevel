/* main.c — Wio-E5 Water Level skeleton.
 *
 * This file intentionally omits CubeMX boilerplate. When you import this
 * project into STM32CubeIDE, generate MX_GPIO_Init / MX_RTC_Init / MX_ADC_Init
 * / MX_LPTIM_Init / MX_SUBGHZ_Init and call them from main().
 *
 * See docs/specs/firmware-architecture.md for the task layout.
 */

#include "config.h"
#include "state_machine.h"

extern void SystemClock_Config(void);
extern void HAL_Init(void);
extern void MX_GPIO_Init(void);
extern void MX_RTC_Init(void);
extern void MX_ADC_Init(void);
extern void MX_LPTIM_Init(void);
extern void MX_SUBGHZ_Init(void);
extern void platform_enter_stop2(void);

int main(void)
{
    HAL_Init();
    SystemClock_Config();   /* MSI 4 MHz for low-power active */
    MX_GPIO_Init();
    MX_RTC_Init();
    MX_ADC_Init();
    MX_LPTIM_Init();
    MX_SUBGHZ_Init();

    sm_init();               /* does persist_init, sensor/battery init, join */

    for (;;) {
        /* Sequencer runs ready tasks; if none, we go to STOP2 and wake on
         * RTC alarm / SUBGHZ IRQ / LPTIM. */
        platform_enter_stop2();
    }
}
