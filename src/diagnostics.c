#include "diagnostics.h"
#include "app_config.h"
#include "app_state.h"
#include "board_if.h"
static uint32_t last_cycle;
void Diagnostics_Init(void) { last_cycle = Board_Millis(); }
void Diagnostics_Task(void) {
    const uint32_t now = Board_Millis();
    if ((uint32_t)(now - last_cycle) < APP_DIAGNOSTIC_PERIOD_MS) return;
    last_cycle = now;
    uint32_t faults = 0;
    if (g_app.uart_status & UART_ST_TIMEOUT) faults |= DIAG_UART_TIMEOUT;
    if (g_app.driver_fault[0]) faults |= DIAG_DRIVER_1;
    if (g_app.driver_fault[1]) faults |= DIAG_DRIVER_2;
    if (g_app.pot_status) faults |= DIAG_POT_FAULT;
    if (g_app.uart_status & (UART_ST_BAD_CRC | UART_ST_BAD_FRAME | UART_ST_BAD_CMD | UART_ST_BAD_RANGE))
        faults |= DIAG_UART_BAD_PKT;
    if (g_app.uart_status & (UART_ST_RX_ERROR | UART_ST_TX_ERROR)) faults |= DIAG_UART_HW;
    if (faults != g_app.diagnostic_flags) {
        g_app.diagnostic_flags = faults;
        g_app.diagnostic_status_updated = true;
    }
    g_app.driver_status_updated = false;
    g_app.pot_status_updated = false;
    g_app.uart_status_updated = false;
    ++g_app.diagnostic_cycle_counter;
    g_app.diagnostic_cycle_done = true;
}
