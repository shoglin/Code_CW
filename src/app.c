#include "app.h"
#include "app_state.h"
#include "board_if.h"
#include "uart_rx.h"
#include "uart_tx.h"
#include "response.h"
#include "feedback.h"
#include "driver_monitor.h"
#include "diagnostics.h"
#include "protection.h"
#include "position_control.h"
#include "motor_outputs.h"
#include "watchdog.h"
void APP_Init(void) {
    APP_StateInit();
    Board_Init();
    MotorOutputs_Init();
    DriverMonitor_Init();
    Feedback_Init();
    PositionControl_Init();
    Diagnostics_Init();
    Protection_Init();
    Watchdog_Init();
    UartRx_Init();
}
void APP_RunOnce(void) {
    UartRx_Task();
    Feedback_Task();
    DriverMonitor_Task();
    Diagnostics_Task();
    Protection_Task();
    PositionControl_Task();
    MotorOutputs_Task();
    Response_Task();
    UartTx_Task();
    Watchdog_Task();
}
void APP_OnUartTxComplete(void) { UartTx_OnComplete(); }
void APP_OnUartError(void) { UartTx_OnError(); }
