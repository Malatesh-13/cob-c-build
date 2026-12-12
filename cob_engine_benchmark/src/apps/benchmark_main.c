#include "crypto.h"
#include "ds.h"
#include <stdio.h>

int main(void) {
    log_info("Executing Cryptographic and Data Structure Benchmark...");
    HashMap *m = map_new(128);
    for (int i = 0; i < 50; ++i) {
        char key[16];
        snprintf(key, sizeof(key), "key_%d", i);
        map_set(m, key, (void *)(intptr_t)(i * 10));
    }
    log_info("Inserted 50 keys into hashmap successfully.");
    uint8_t hash[32];
    crypto_sha256((const uint8_t *)"cob_engine_benchmark", 20, hash);
    log_info("SHA256 digest calculated.");
    map_free(m);
    log_info("Benchmark complete!");
    return 0;
}
