#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
void Host_AdvanceMs(uint32_t delta);
void Host_SetAdcSamples(const uint16_t samples[4]);
void Host_SetDriverFault(unsigned i, bool fault);
void Host_InjectUartRx(const uint8_t *data, size_t size);
void Host_CompleteUartTx(void);
float Host_MotorDuty(unsigned i);
bool Host_LastTx(size_t *size, uint8_t *out, size_t cap);
unsigned Host_WatchdogRefreshes(void);
