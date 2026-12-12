#include "protocol.h"
#include <string.h>
#include <limits.h>
#include <float.h>
_Static_assert(CHAR_BIT == 8 && sizeof(float) == 4 && FLT_RADIX == 2,
               "Expected IEEE754-like 32-bit float / byte");
uint16_t Proto_CRC16(const uint8_t *p, size_t n) {
    uint16_t crc = 0xFFFFu;
    for (size_t i = 0; i < n; ++i) {
        crc ^= (uint16_t)p[i] << 8;
        for (unsigned j = 0; j < 8; ++j)
            crc = (crc & 0x8000u) ? (uint16_t)((crc << 1) ^ 0x1021u) : (uint16_t)(crc << 1);
    }
    return crc;
}
size_t Proto_Encode(uint8_t *dst, size_t cap, uint8_t command,
                    const uint8_t *payload, size_t n) {
    if (!dst || n > PROTO_MAX_PAYLOAD || cap < n + 6u || (n && !payload)) return 0;
    dst[0] = PROTO_SYNC_0;
    dst[1] = PROTO_SYNC_1;
    dst[2] = (uint8_t)n;
    dst[3] = command;
    if (n) memcpy(dst + 4, payload, n);
    uint16_t crc = Proto_CRC16(dst + 2, n + 2u);
    dst[n + 4] = (uint8_t)crc;
    dst[n + 5] = (uint8_t)(crc >> 8);
    return n + 6u;
}
float Proto_ReadF32LE(const uint8_t p[4]) {
    uint32_t bits = ((uint32_t)p[0]) | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
    float f;
    memcpy(&f, &bits, sizeof(f));
    return f;
}
void Proto_WriteF32LE(uint8_t p[4], float f) {
    uint32_t bits;
    memcpy(&bits, &f, sizeof(bits));
    p[0]=(uint8_t)bits; p[1]=(uint8_t)(bits>>8); p[2]=(uint8_t)(bits>>16); p[3]=(uint8_t)(bits>>24);
}
void Proto_WriteU32LE(uint8_t p[4], uint32_t v) {
    p[0]=(uint8_t)v; p[1]=(uint8_t)(v>>8); p[2]=(uint8_t)(v>>16); p[3]=(uint8_t)(v>>24);
}
