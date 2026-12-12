#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
/* Implemented by platform/stm32/board_stm32.c or platform/host/board_host.c.
 * STM32 CubeMX peripherals (MX_*_Init) must be initialized BEFORE Board_Init.
 */
void Board_Init(void);
uint32_t Board_Millis(void);
void Board_SetRS485Tx(bool transmit);
bool Board_StartUartRxCircular(uint8_t *buffer, size_t size);
size_t Board_UartRxWritePos(size_t size);
bool Board_StartUartTxDma(const uint8_t *frame, size_t size);
/* Returns true only for a COMPLETE set of four ADC measurements. */
bool Board_GetAdcSet(uint16_t adc[4]);
bool Board_RestartADC(void);
bool Board_ReadDriverFault(unsigned driver); /* active-low nFAULT -> true */
void Board_SetMotor(unsigned motor, float duty_fraction, bool dir);
void Board_RefreshIWDG(void);
