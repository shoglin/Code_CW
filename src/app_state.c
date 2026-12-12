#include "app_state.h"
#include <string.h>
app_state_t g_app;
void APP_StateInit(void) {
    memset(&g_app, 0, sizeof(g_app));
    g_app.tx_enable = true; /* diagnostic replies remain possible on faults */
    g_app.pot_status = (1u << APP_MOTORS) - 1u; /* unknown feedback at start */
}
void APP_UartStatusSet(uint32_t flags) {
    uint32_t next = g_app.uart_status | flags;
    if (next != g_app.uart_status) { g_app.uart_status = next; g_app.uart_status_updated = true; }
}
void APP_UartStatusClear(uint32_t flags) {
    uint32_t next = g_app.uart_status & ~flags;
    if (next != g_app.uart_status) { g_app.uart_status = next; g_app.uart_status_updated = true; }
}
