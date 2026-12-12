#include "watchdog.h"
#include "board_if.h"
#include "app_config.h"
#include "app_state.h"
static uint32_t last_check;
static uint32_t prev_control;
static uint32_t prev_diagnostic;
void Watchdog_Init(void) {
    last_check = Board_Millis();
    prev_control = g_app.control_cycle_counter;
    prev_diagnostic = g_app.diagnostic_cycle_counter;
}
void Watchdog_Task(void) {
    const uint32_t now = Board_Millis();
    if ((uint32_t)(now - last_check) < APP_IWDG_CHECK_MS) return;
    last_check = now;
    if (g_app.control_cycle_counter != prev_control &&
        g_app.diagnostic_cycle_counter != prev_diagnostic) {
        prev_control = g_app.control_cycle_counter;
        prev_diagnostic = g_app.diagnostic_cycle_counter;
#if APP_ENABLE_IWDG
        Board_RefreshIWDG();
#endif
        g_app.control_cycle_done = false;
        g_app.diagnostic_cycle_done = false;
    }
    /* If progress has stopped, intentionally do NOT refresh IWDG. */
}
