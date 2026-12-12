#include "uart_tx.h"
#include "app_state.h"
#include "board_if.h"
void UartTx_Task(void) {
    if (!g_app.tx_enable || !g_app.tx_frame_ready || g_app.uart_tx_busy) return;
    g_app.uart_tx_busy = true; /* set BEFORE starting DMA to avoid IRQ race */
    Board_SetRS485Tx(true);
    g_app.rs485_tx_mode = true;
    if (Board_StartUartTxDma(g_app.tx_frame, g_app.tx_frame_len)) {
        g_app.tx_frame_ready = false;
    } else {
        APP_UartStatusSet(UART_ST_TX_ERROR);
        Board_SetRS485Tx(false);
        g_app.rs485_tx_mode = false;
        g_app.uart_tx_busy = false;
        /* Keep tx_frame_ready = true for retry. */
    }
}
void UartTx_OnComplete(void) {
    Board_SetRS485Tx(false);
    g_app.rs485_tx_mode = false;
    g_app.uart_tx_busy = false;
}
void UartTx_OnError(void) {
    Board_SetRS485Tx(false);
    g_app.rs485_tx_mode = false;
    g_app.uart_tx_busy = false;
    APP_UartStatusSet(UART_ST_TX_ERROR);
    /* If a TX DMA transfer failed after start, that frame may be incomplete.
     * It is NOT automatically retried because retry could duplicate a command. */
}
