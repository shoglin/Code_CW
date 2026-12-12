#include "response.h"
#include "app_state.h"
#include "protocol.h"
#include <string.h>
void Response_Task(void) {
    if (!g_app.response_request || !g_app.tx_enable ||
        g_app.tx_frame_ready || g_app.uart_tx_busy) return;
    /* Example response: req_cmd, result, feedback_flags, 4x float32 angle,
     * diagnostic_flags, protection_status, pot_status, uart_status. */
    uint8_t data[35];
    data[0] = g_app.request_cmd;
    data[1] = (uint8_t)g_app.response_result;
    data[2] = g_app.telemetry_data_valid ? 1u : 0u;
    for (unsigned i = 0; i < APP_MOTORS; ++i) {
        if (g_app.angle_valid[i]) data[2] |= (uint8_t)(1u << (i + 1u));
        Proto_WriteF32LE(&data[3u + 4u * i], g_app.angle_actual[i]);
    }
    Proto_WriteU32LE(&data[19], g_app.diagnostic_flags);
    Proto_WriteU32LE(&data[23], g_app.protection_status);
    Proto_WriteU32LE(&data[27], g_app.pot_status);
    Proto_WriteU32LE(&data[31], g_app.uart_status);
    size_t n = Proto_Encode(g_app.tx_frame, sizeof(g_app.tx_frame),
                            PROTO_CMD_TELEMETRY, data, sizeof(data));
    if (n != 0u) {
        g_app.tx_frame_len = n;
        g_app.tx_frame_ready = true;
        g_app.response_request = false;
        /* Status values remain readable; event flag consumed by telemetry. */
        g_app.protection_state_changed = false;
        g_app.protection_tx_changed = false;
    }
}
