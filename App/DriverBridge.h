#ifndef ESPFLASH_DRIVER_BRIDGE_H
#define ESPFLASH_DRIVER_BRIDGE_H
#include <stdint.h>
#include <stddef.h>

// 0=success, 1=service absent, 2=open failed, 3=call failed,
// 4=unexpected response. The OS return code is returned separately.
int espflash_probe(uint64_t *version, int32_t *osStatus);
int espflash_sync(uint8_t *reply, size_t *length, int32_t *osStatus);
#endif
