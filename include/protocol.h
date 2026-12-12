#pragma once
#include <stdint.h>
#include <stddef.h>
#define PROTO_SYNC_0 0xA5u
#define PROTO_SYNC_1 0x5Au
#define PROTO_CMD_SET_ANGLES 0x01u
#define PROTO_CMD_TELEMETRY  0x81u
#define PROTO_MAX_PAYLOAD 64u
/* Frame = A5 5A LEN CMD DATA[LEN] CRC_LO CRC_HI.
 * CRC16-CCITT-FALSE of LEN CMD DATA (poly 0x1021, init 0xFFFF).
 * Angle float32 little-endian. EXAMPLE, replace when final protocol given. */
uint16_t Proto_CRC16(const uint8_t *data, size_t len);
size_t Proto_Encode(uint8_t *dst, size_t cap, uint8_t command,
                    const uint8_t *payload, size_t payload_size);
float Proto_ReadF32LE(const uint8_t src[4]);
void Proto_WriteF32LE(uint8_t dst[4], float value);
void Proto_WriteU32LE(uint8_t dst[4], uint32_t value);
