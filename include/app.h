#pragma once
void APP_Init(void);
void APP_RunOnce(void);
/* HAL UART callbacks call these after complete transmission / error. */
void APP_OnUartTxComplete(void);
void APP_OnUartError(void);
