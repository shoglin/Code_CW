#include "protection.h"
#include "app_state.h"
static void update_bools(bool dst[APP_MOTORS], bool value, bool *updated) {
    for (unsigned i = 0; i < APP_MOTORS; ++i) {
        if (dst[i] != value) { dst[i] = value; *updated = true; }
    }
}
void Protection_Init(void) {
    /* Defaults remain disabled until all safety conditions are met. */
}
void Protection_Task(void) {
    uint32_t status = 0;
    if (g_app.diagnostic_flags & DIAG_UART_TIMEOUT) status |= PROTECT_COMM;
    if (g_app.diagnostic_flags & (DIAG_DRIVER_1 | DIAG_DRIVER_2 | DIAG_UART_HW)) status |= PROTECT_DRIVER;
    if (g_app.diagnostic_flags & DIAG_POT_FAULT) status |= PROTECT_SENSOR;
    if (!g_app.have_valid_command) status |= PROTECT_NO_CMD;
    const bool permit = status == 0u;
    update_bools(g_app.control_enable, permit, &g_app.control_permissions_updated);
    update_bools(g_app.driver_enable, permit, &g_app.driver_permissions_updated);
    if (g_app.protection_status != status) {
        g_app.protection_status = status;
        g_app.protection_state_changed = true;
    }
    /* Keep UART TX enabled for diagnostics even when motors are inhibited.
     * Other policy may be configured here; protection_tx_changed stays
     * reserved for notifying an actual tx_enable transition. */
    if (g_app.diagnostic_status_updated) g_app.diagnostic_status_updated = false;
}
