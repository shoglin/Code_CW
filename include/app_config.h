#pragma once

/* Hardware mapping: PE14/TIM1_CH4, PE12/TIM1_CH3N,
 * PB0/TIM3_CH3, PA6/TIM3_CH1. DIR: PE13, PE11, PC5, PA5.
 * UART3: PC10/PC11; RS485 direction PC12. ADC1: PC0..PC3.
 * nFAULT: PE10, PA4 (active LOW).
 * These are configuration examples, NOT measured mechanism constants.
 */
#define APP_MOTORS                 4u
#define APP_DRIVERS                2u
#define APP_RX_DMA_SIZE          256u
#define APP_TX_FRAME_MAX          96u
#define APP_UART_TIMEOUT_MS      500u
#define APP_FRAME_TIMEOUT_MS     100u
#define APP_CONTROL_PERIOD_MS     10u
#define APP_DIAGNOSTIC_PERIOD_MS  20u
#define APP_IWDG_CHECK_MS        100u
#define APP_ADC_TIMEOUT_MS       200u
#define APP_DIR_GUARD_MS          20u

/* Set to 1 only AFTER entering real potentiometer ADC/angle calibration
 * below. Safe default keeps all motors disabled until calibrated. */
#ifndef APP_POT_CALIBRATION_READY
#define APP_POT_CALIBRATION_READY 0
#endif

/* ADC raw calibration and corresponding mechanical angle degrees.
 * Replace all four arrays with real measurements before motor operation. */
static const unsigned short APP_POT_ADC_MIN[APP_MOTORS] = {128,128,128,128};
static const unsigned short APP_POT_ADC_MAX[APP_MOTORS] = {3968,3968,3968,3968};
static const float APP_POT_DEG_MIN[APP_MOTORS] = {0,0,0,0};
static const float APP_POT_DEG_MAX[APP_MOTORS] = {180,180,180,180};

/* Initial controller gains are deliberately zero: do not activate motors
 * before tuning / mechanical testing. Duty is a fraction 0 .. 1. */
static const float APP_PID_KP[APP_MOTORS] = {0,0,0,0};
static const float APP_PID_KI[APP_MOTORS] = {0,0,0,0};
static const float APP_PID_KD[APP_MOTORS] = {0,0,0,0};

/* 0: do NOT refresh a configured IWDG. Enable after full integration.
 * Do not enable IWDG in CubeMX while this option is zero. */
#ifndef APP_ENABLE_IWDG
#define APP_ENABLE_IWDG 0
#endif
