#ifndef CRYPTO_H
#define CRYPTO_H
#include "core.h"

void crypto_sha256(const uint8_t *data, size_t len, uint8_t out[32]);
void crypto_blake3(const uint8_t *data, size_t len, uint8_t out[32]);
uint32_t crypto_crc32(const uint8_t *data, size_t len);

#endif
