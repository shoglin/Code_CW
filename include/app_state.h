#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "app_config.h"

#define UART_ST_TIMEOUT    (1u << 0)
#define UART_ST_BAD_CRC    (1u << 1)
#define UART_ST_BAD_FRAME  (1u << 2)
#define UART_ST_BAD_CMD    (1u << 3)
#define UART_ST_BAD_RANGE  (1u << 4)
#define UART_ST_RX_ERROR   (1u << 5)
#define UART_ST_TX_ERROR   (1u << 6)

#define DIAG_UART_TIMEOUT  (1u << 0)
#define DIAG_DRIVER_1      (1u << 1)
#define DIAG_DRIVER_2      (1u << 2)
#define DIAG_POT_FAULT     (1u << 3)
#define DIAG_UART_BAD_PKT  (1u << 4)
#define DIAG_UART_HW       (1u << 5)

#define PROTECT_COMM       (1u << 0)
#define PROTECT_DRIVER     (1u << 1)
#define PROTECT_SENSOR     (1u << 2)
#define PROTECT_NO_CMD     (1u << 3)

/* Response result sent in telemetry (example protocol, not user-specified). */
typedef enum { RESPONSE_OK = 0, RESPONSE_BAD_RANGE = 1,
               RESPONSE_UNSUPPORTED = 2 } response_result_t;

typedef struct {
    float angle_set[APP_MOTORS];
    float angle_actual[APP_MOTORS];
    bool angle_valid[APP_MOTORS];
    bool new_setpoint_flag;
    bool feedback_updated;
    uint32_t pot_status;
    bool pot_status_updated;
    bool telemetry_data_valid;

    bool driver_fault[APP_DRIVERS];
    bool driver_status_updated;
    uint32_t uart_status;
    bool uart_status_updated;
    uint32_t diagnostic_flags;
    bool diagnostic_status_updated;

    bool control_enable[APP_MOTORS];
    bool control_permissions_updated;
    bool driver_enable[APP_MOTORS];
    bool driver_permissions_updated;
    uint32_t protection_status;
    bool protection_state_changed;
    bool tx_enable;
    bool protection_tx_changed;
    bool driver_monitor_reset;
    bool adc_reinit_request;

    float pwm_duty[APP_MOTORS];
    bool motor_dir[APP_MOTORS];
    bool control_cmd_valid;
    bool control_cycle_done;
    uint32_t control_cycle_counter;
    bool diagnostic_cycle_done;
    uint32_t diagnostic_cycle_counter;

    uint8_t request_cmd;
    response_result_t response_result;
    bool response_request;
    uint8_t tx_frame[APP_TX_FRAME_MAX];
    size_t tx_frame_len;
    bool tx_frame_ready;
    volatile bool uart_tx_busy; /* also written from USART3 IRQ */
    bool rs485_tx_mode;
    uint32_t last_valid_cmd_ms;
    bool have_valid_command;
} app_state_t;

extern app_state_t g_app;
void APP_StateInit(void);
void APP_UartStatusSet(uint32_t flags);
void APP_UartStatusClear(uint32_t flags);
