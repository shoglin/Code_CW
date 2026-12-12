#include "driver_monitor.h"
#include "app_state.h"
#include "board_if.h"
void DriverMonitor_Init(void) {
    for (unsigned i=0; i<APP_DRIVERS; ++i) g_app.driver_fault[i] = true;
}
void DriverMonitor_Task(void) {
    bool changed = false;
    for (unsigned i=0; i<APP_DRIVERS; ++i) {
        const bool current = Board_ReadDriverFault(i);
        if (current != g_app.driver_fault[i]) changed = true;
        g_app.driver_fault[i] = current;
    }
    if (changed || g_app.driver_monitor_reset) g_app.driver_status_updated = true;
    g_app.driver_monitor_reset = false;
}
