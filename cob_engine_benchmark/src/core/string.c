#include "core.h"
#include <string.h>
#include <stdlib.h>

char *core_strdup(const char *s) {
    if (!s) return NULL;
    size_t len = strlen(s);
    char *res = (char *)malloc(len + 1);
    if (res) { memcpy(res, s, len); res[len] = '\0'; }
    return res;
}

size_t core_strlen(const char *s) {
    return s ? strlen(s) : 0;
}
