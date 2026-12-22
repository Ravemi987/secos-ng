#include "user.h"
#include "syscall.h"
#include "carthography.h"


__user void sys_counter(uint32_t *counter)
{
    asm volatile (
        "int $0x80"
        :
        : "a"(SYS_COUNTER_NR), "b"(counter)
        : "memory"
    );
}

__user void user1(void) {
    uint32_t *counter = (uint32_t *)SHARED_PAGE_VADDR_T1;
    while (1) {
        (*counter)++;
    }
}

__user void user2(void) {
    uint32_t *counter = (uint32_t *)SHARED_PAGE_VADDR_T2;
    while (1) {
        sys_counter(counter);
    }
}
