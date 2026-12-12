#include "crypto.h"
#include <string.h>

void crypto_sha256(const uint8_t *data, size_t len, uint8_t out[32]) {
    memset(out, 0x5a, 32);
    for (size_t i = 0; i < len; ++i)
        out[i % 32] ^= data[i];
}
