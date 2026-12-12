
#include "app.h"
#include "app_state.h"
#include "app_config.h"
#include "board_host.h"
#include "protocol.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <math.h>

static void tick(unsigned dt)
{
    Host_AdvanceMs(dt);
    APP_RunOnce();
}
static void build_set_cmd(uint8_t out[22], const float angles[4])
{
    uint8_t bytes[16];
    for (unsigned i = 0; i < 4; i++)
        Proto_WriteF32LE(bytes + i * 4, angles[i]);
    assert(Proto_Encode(out, 22, PROTO_CMD_SET_ANGLES, bytes, 16) == 22);
}
int main(void)
{
    APP_Init();
    /* Motors must be off at power-on and without communication. */
    tick(25);
    assert((g_app.diagnostic_flags & DIAG_UART_TIMEOUT) == 0);
    assert((g_app.protection_status & PROTECT_NO_CMD) != 0);
    for (unsigned i = 0; i < 4; i++)
        assert(Host_MotorDuty(i) == 0.0f);
    assert(g_app.diagnostic_cycle_counter == 1);
    const uint16_t adc[4] = {2048, 2048, 2048, 2048};
    Host_SetAdcSamples(adc);
    tick(25);
    assert(g_app.pot_status == 0);
    assert(g_app.angle_valid[0] && g_app.telemetry_data_valid);
    const float angles[4] = {70.0f, 75.0f, 85.0f, 95.0f};
    uint8_t frame[22];
    build_set_cmd(frame, angles);
    Host_InjectUartRx(frame, 22);
    tick(10);
    assert(g_app.have_valid_command);
    assert(g_app.angle_set[0] == 70.0f);
    assert(!g_app.response_request);
    assert(g_app.uart_tx_busy && !g_app.tx_frame_ready);
    uint8_t reply[96];
    size_t reply_n = 0;
    assert(Host_LastTx(&reply_n, reply, sizeof(reply)));
    assert(reply_n == 41 && reply[3] == PROTO_CMD_TELEMETRY);
    uint16_t reply_crc = (uint16_t)reply[reply_n - 2] | ((uint16_t)reply[reply_n - 1] << 8);
    assert(reply_crc == Proto_CRC16(reply + 2, reply_n - 4));
    assert((g_app.uart_status & UART_ST_TIMEOUT) == 0);
    tick(10); /* diagnostics runs every 20 ms, not on every app iteration */
    assert(g_app.control_enable[0]);
    Host_CompleteUartTx();
    assert(!g_app.uart_tx_busy);
    assert(g_app.control_cycle_counter >= 4);
    Host_SetDriverFault(0, true);
    tick(25);
    assert((g_app.diagnostic_flags & DIAG_DRIVER_1) != 0);
    assert(!g_app.driver_enable[0]);
    for (unsigned i = 0; i < 4; i++)
        assert(Host_MotorDuty(i) == 0.0f);
    Host_SetDriverFault(0, false);
    tick(25);
    assert((g_app.diagnostic_flags & DIAG_DRIVER_1) == 0);
    /* CRC failure must not update setpoints. */
    build_set_cmd(frame, angles);
    frame[6] ^= 0x80;
    Host_InjectUartRx(frame, 22);
    tick(10);
    assert(g_app.uart_status & UART_ST_BAD_CRC);
    assert(g_app.angle_set[0] == 70.0f);
    /* Communication timeout must inhibit drives. */
    tick(APP_UART_TIMEOUT_MS + 40);
    assert(g_app.uart_status & UART_ST_TIMEOUT);
    assert((g_app.protection_status & PROTECT_COMM) != 0);
    printf("All host tests passed.\n");
    return 0;
}
