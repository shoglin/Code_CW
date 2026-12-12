/* This file is compiled ONLY in the Cortex-M4 target.
 * Requires CubeMX-generated Core and STM32CubeF4 HAL drivers.
 */
#include "board_if.h"
#include "app.h"
#include "app_state.h"
#include "app_config.h"
#include "main.h"
#include "adc.h"
#include "dma.h"
#include "usart.h"
#include "tim.h"
#if APP_ENABLE_IWDG
#include "iwdg.h"
#endif
#include <string.h>

/* One ADC scan per half-buffer; each scan includes channels 10..13.
 * ADC1 + DMA2, 12-bit, scan continuous, DMA circular, Memory halfword,
 * peripheral halfword; sample count 8 (two four-channel scans). */
static uint16_t adc_double_buffer[8];
static volatile uint16_t last_adc[APP_MOTORS];
static volatile bool adc_new;

static GPIO_TypeDef *const dir_ports[APP_MOTORS] = {GPIOE,GPIOE,GPIOC,GPIOA};
static const uint16_t dir_pins[APP_MOTORS] = {GPIO_PIN_13,GPIO_PIN_11,GPIO_PIN_5,GPIO_PIN_5};

/* TIM1_CH3N is complementary PWM: CubeMX must configure CH3 and CH3N
 * output polarity correctly. M2 timer is independent from M1 timer CH4. */
static void timer_compare(unsigned channel, uint32_t pulse) {
    switch (channel) {
    case 0: __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_4, pulse); break;
    case 1: __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_3, pulse); break;
    case 2: __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_3, pulse); break;
    case 3: __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, pulse); break;
    default: break;
    }
}
void Board_SetRS485Tx(bool transmit) {
    /* Confirm DE & /RE wiring on ADM2682E in Altium.
     * This assumes PC12=1 enables TX and PC12=0 enables RX. */
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_12, transmit ? GPIO_PIN_SET : GPIO_PIN_RESET);
}
void Board_SetMotor(unsigned m, float duty, bool dir) {
    if (m >= APP_MOTORS) return;
    if (duty < 0.0f) duty = 0.0f;
    if (duty > 1.0f) duty = 1.0f;
    TIM_HandleTypeDef *h = (m < 2) ? &htim1 : &htim3;
    uint32_t arr = __HAL_TIM_GET_AUTORELOAD(h);
    uint32_t pulse = (uint32_t)((float)(arr + 1u) * duty);
    if (pulse > arr) pulse = arr; /* avoid timer period overflow */
    timer_compare(m, 0u);
    HAL_GPIO_WritePin(dir_ports[m], dir_pins[m], dir ? GPIO_PIN_SET : GPIO_PIN_RESET);
    timer_compare(m, pulse);
}
void Board_Init(void) {
    Board_SetRS485Tx(false);
    /* M2 uses TIM1_CH3N. For PWM1 with CCR=0 its native complementary
     * output would be HIGH (!). Invert CH3N's polarity so ZERO compare
     * produces a LOW signal at PE12. Also configure OCNPolarity=LOW in
     * CubeMX; this explicit register setting protects against mismatch. */
    SET_BIT(TIM1->CCER, TIM_CCER_CC3NP);
    for (unsigned i = 0; i < APP_MOTORS; ++i) Board_SetMotor(i, 0.0f, false);
    /* Start normal PWM and complementary PWM separately. */
    if (HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_4) != HAL_OK) Error_Handler();
    if (HAL_TIMEx_PWMN_Start(&htim1, TIM_CHANNEL_3) != HAL_OK) Error_Handler();
    if (HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_3) != HAL_OK) Error_Handler();
    if (HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1) != HAL_OK) Error_Handler();
    if (HAL_ADC_Start_DMA(&hadc1, (uint32_t *)adc_double_buffer, 8u) != HAL_OK) Error_Handler();
}
uint32_t Board_Millis(void) { return HAL_GetTick(); }
bool Board_StartUartRxCircular(uint8_t *buf, size_t n) {
    return n <= 0xFFFFu && HAL_UART_Receive_DMA(&huart3, buf, (uint16_t)n) == HAL_OK;
}
size_t Board_UartRxWritePos(size_t n) {
    if (huart3.hdmarx == NULL || n == 0) return 0;
    /* On wrap, NDTR is automatically reloaded by circular DMA. */
    return (n - __HAL_DMA_GET_COUNTER(huart3.hdmarx)) % n;
}
bool Board_StartUartTxDma(const uint8_t *frame, size_t n) {
    return n && n <= 0xFFFFu && HAL_UART_Transmit_DMA(&huart3, (uint8_t *)frame, (uint16_t)n) == HAL_OK;
}
static void adc_copy_half(unsigned base) {
    for (unsigned i=0; i<APP_MOTORS; ++i) last_adc[i] = adc_double_buffer[base+i];
    adc_new = true;
}
void HAL_ADC_ConvHalfCpltCallback(ADC_HandleTypeDef *h) {
    if (h->Instance == ADC1) adc_copy_half(0u);
}
void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *h) {
    if (h->Instance == ADC1) adc_copy_half(4u);
}
bool Board_GetAdcSet(uint16_t adc[4]) {
    bool ok;
    uint32_t state = __get_PRIMASK();
    __disable_irq();
    ok = adc_new;
    if (ok) {
        for (unsigned i=0; i<APP_MOTORS; ++i) adc[i] = last_adc[i];
        adc_new = false;
    }
    if (!state) __enable_irq();
    return ok;
}
bool Board_RestartADC(void) {
    (void)HAL_ADC_Stop_DMA(&hadc1);
    adc_new = false;
    return HAL_ADC_Start_DMA(&hadc1, (uint32_t *)adc_double_buffer, 8u) == HAL_OK;
}
bool Board_ReadDriverFault(unsigned i) {
    if (i == 0) return HAL_GPIO_ReadPin(GPIOE, GPIO_PIN_10) == GPIO_PIN_RESET;
    if (i == 1) return HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_4) == GPIO_PIN_RESET;
    return true; /* unknown index -> fail safe */
}
void Board_RefreshIWDG(void) {
#if APP_ENABLE_IWDG
    (void)HAL_IWDG_Refresh(&hiwdg);
#endif
}
void HAL_UART_TxCpltCallback(UART_HandleTypeDef *h) {
    if (h->Instance == USART3) APP_OnUartTxComplete();
}
void HAL_UART_ErrorCallback(UART_HandleTypeDef *h) {
    if (h->Instance == USART3) {
        APP_UartStatusSet(UART_ST_RX_ERROR);
        /* For TX DMA faults, may need explicit HAL abort/recovery. */
        if (g_app.uart_tx_busy) APP_OnUartError();
    }
}
