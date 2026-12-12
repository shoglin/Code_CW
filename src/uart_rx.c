#include "uart_rx.h"
#include "app_config.h"
#include "app_state.h"
#include "board_if.h"
#include "protocol.h"
#include <stdbool.h>
#include <math.h>
#include <string.h>

static uint8_t rx_dma[APP_RX_DMA_SIZE];
static size_t read_pos;
static uint8_t packet[PROTO_MAX_PAYLOAD + 4u]; /* LEN CMD DATA CRC16 */
static size_t stored, needed;
static uint32_t last_byte_ms;
static enum { SEEK_A5, SEEK_5A, GET_LENGTH, GET_BODY } parser_state;

static void reset_parser(void) {
    parser_state = SEEK_A5;
    stored = needed = 0;
}
static void parse_packet(uint32_t now) {
    const uint8_t n = packet[0];
    const uint16_t got = (uint16_t)packet[n + 2u] | (uint16_t)((uint16_t)packet[n + 3u] << 8);
    if (got != Proto_CRC16(packet, (size_t)n + 2u)) {
        APP_UartStatusSet(UART_ST_BAD_CRC);
        return;
    }
    APP_UartStatusClear(UART_ST_BAD_CRC | UART_ST_BAD_FRAME);
    const uint8_t command = packet[1];
    if (command != PROTO_CMD_SET_ANGLES || n != APP_MOTORS * 4u) {
        APP_UartStatusSet(UART_ST_BAD_CMD);
        return;
    }
    APP_UartStatusClear(UART_ST_BAD_CMD);
    /* A valid framed command means the communication link is alive.
     * Range errors are reported separately and do not imply link failure. */
    g_app.last_valid_cmd_ms = now;
    g_app.have_valid_command = true;
    APP_UartStatusClear(UART_ST_TIMEOUT);
    bool accepted = true;
    float new_angles[APP_MOTORS];
    for (unsigned i = 0; i < APP_MOTORS; ++i) {
        new_angles[i] = Proto_ReadF32LE(&packet[2u + i * 4u]);
        const float lo = fminf(APP_POT_DEG_MIN[i], APP_POT_DEG_MAX[i]);
        const float hi = fmaxf(APP_POT_DEG_MIN[i], APP_POT_DEG_MAX[i]);
        if (!isfinite(new_angles[i]) || new_angles[i] < lo || new_angles[i] > hi) accepted = false;
    }
    if (accepted) {
        memcpy(g_app.angle_set, new_angles, sizeof(new_angles));
        g_app.new_setpoint_flag = true;
        g_app.response_result = RESPONSE_OK;
        APP_UartStatusClear(UART_ST_BAD_RANGE);
    } else {
        APP_UartStatusSet(UART_ST_BAD_RANGE);
        g_app.response_result = RESPONSE_BAD_RANGE;
    }
    g_app.request_cmd = command;
    g_app.response_request = true;
}
static void ingest(uint8_t b, uint32_t now) {
    if (parser_state != SEEK_A5 && (uint32_t)(now - last_byte_ms) > APP_FRAME_TIMEOUT_MS) {
        APP_UartStatusSet(UART_ST_BAD_FRAME);
        reset_parser();
    }
    last_byte_ms = now;
    switch (parser_state) {
    case SEEK_A5:
        if (b == PROTO_SYNC_0) parser_state = SEEK_5A;
        break;
    case SEEK_5A:
        if (b == PROTO_SYNC_1) parser_state = GET_LENGTH;
        else parser_state = (b == PROTO_SYNC_0) ? SEEK_5A : SEEK_A5;
        break;
    case GET_LENGTH:
        if (b > PROTO_MAX_PAYLOAD) {
            APP_UartStatusSet(UART_ST_BAD_FRAME);
            reset_parser();
        } else {
            packet[0] = b;
            stored = 1u;
            needed = (size_t)b + 4u;
            parser_state = GET_BODY;
        }
        break;
    case GET_BODY:
        packet[stored++] = b;
        if (stored == needed) {
            parse_packet(now);
            reset_parser();
        }
        break;
    }
}
void UartRx_Init(void) {
    read_pos = 0;
    g_app.last_valid_cmd_ms = Board_Millis(); /* start timeout grace at boot */
    reset_parser();
    if (!Board_StartUartRxCircular(rx_dma, sizeof(rx_dma))) APP_UartStatusSet(UART_ST_RX_ERROR);
}
void UartRx_Task(void) {
    const uint32_t now = Board_Millis();
    if (parser_state != SEEK_A5 && (uint32_t)(now - last_byte_ms) > APP_FRAME_TIMEOUT_MS) {
        APP_UartStatusSet(UART_ST_BAD_FRAME);
        reset_parser();
    }
    /* One pending response at a time: do not overwrite command metadata.
     * The ring can overrun when not serviced frequently enough; size the
     * buffer and host command rate accordingly. */
    if (!g_app.response_request) {
        size_t end = Board_UartRxWritePos(sizeof(rx_dma));
        size_t processed = 0;
        while (read_pos != end && processed < sizeof(rx_dma) && !g_app.response_request) {
            uint8_t b = rx_dma[read_pos];
            read_pos = (read_pos + 1u) % sizeof(rx_dma);
            ++processed;
            ingest(b, now);
        }
    }
    if ((uint32_t)(now - g_app.last_valid_cmd_ms) >= APP_UART_TIMEOUT_MS)
        APP_UartStatusSet(UART_ST_TIMEOUT);
    else
        APP_UartStatusClear(UART_ST_TIMEOUT);
}
