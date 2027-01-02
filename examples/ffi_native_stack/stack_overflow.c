#include <stdint.h>

/* Recurses past any thread stack. The volatile frame keeps each level. */
int64_t stack_dive(int64_t n) {
    volatile char frame[512];
    frame[0] = (char) n;
    return n <= 0 ? 0 : stack_dive(n - 1) + frame[0];
}
