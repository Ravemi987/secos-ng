#include "user.h"

#define __user __attribute__((section(".user")))

__user void sys_counter(uint32_t *counter) {
    *counter = 0;
    return;
}

__user void user1(void) {
    uint32_t *counter = (uint32_t *)0x00B00000;
    while (1) {
        (*counter)++;
    }
}

__user void user2(void) {
    uint32_t *counter = (uint32_t *)0x00C00000;
    while (1) {
        sys_counter(counter);
    }
}
