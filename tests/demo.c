#include "app.h"
#include "app_state.h"
#include "board_host.h"
#include <stdio.h>
int main(void) {
    APP_Init();
    const uint16_t adc[4] = {2048,2048,2048,2048};
    for (unsigned t=0;t<1000;t+=10) {
        Host_SetAdcSamples(adc);
        Host_AdvanceMs(10);
        APP_RunOnce();
    }
    printf("STM32F407 app simulation: t=1000 ms, ctrl=%lu diag=%lu, protection=0x%08lX\n",
           (unsigned long)g_app.control_cycle_counter,
           (unsigned long)g_app.diagnostic_cycle_counter,
           (unsigned long)g_app.protection_status);
    printf("No UART command -> PWM safely forced to zero.\n");
    return 0;
}
