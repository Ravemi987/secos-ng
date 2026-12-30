#include "tests.h"
#include "carthography.h"
#include "syscall.h"
#include <debug.h>
#include <types.h>

#ifdef ENABLE_TESTS

#ifndef SYS_UNKNOWN_NR
#define SYS_UNKNOWN_NR 0xDEADU
#endif

typedef struct __attribute__((packed)) {
  uint16_t limit;
  uint32_t base;
} test_gdtr_t;

static void call_syscall_ctx(uint32_t nr, uint32_t arg_ebx) {
  int_ctx_t ctx;
  uint8_t *p = (uint8_t *)&ctx;
  for (uint32_t i = 0; i < (uint32_t)sizeof(ctx); i++) {
    p[i] = 0U;
  }
  ctx.gpr.eax.raw = nr;
  ctx.gpr.ebx.raw = arg_ebx;
  syscall_handler(&ctx);
}

static void read_gdtr(test_gdtr_t *out) {
  __asm__ volatile("sgdt %0" : "=m"(*out) : : "memory");
}

/* 1. Garde de pointeurs sur syscall_handler */
void test_syscall_pointer_guards(void) {
  debug("[test] --- syscall_pointer_guards ---\n");

  call_syscall_ctx(SYS_COUNTER_NR, 0x00000000U);
  call_syscall_ctx(SYS_COUNTER_NR, 0x00100000U);
  call_syscall_ctx(SYS_COUNTER_NR, 0x00600000U);
  call_syscall_ctx(SYS_COUNTER_NR, 0x00A03000U);
  call_syscall_ctx(SYS_COUNTER_NR, 0xDEADBEEFU);
  call_syscall_ctx(SYS_COUNTER_NR, 0xFFFFFFFCU);
  call_syscall_ctx(SYS_COUNTER_NR, 0x00A01001U);

  debug("[test] skip 0xa02000 under pgd_krn (validated by user2)\n");
}

/* 2. Enchaînement rejet -> inconnu -> continuité */
void test_syscall_abi_and_logs(void) {
  debug("[test] --- syscall_abi_and_logs ---\n");

  call_syscall_ctx(SYS_COUNTER_NR, 0x00000000U);
  call_syscall_ctx(SYS_COUNTER_NR, 0xDEADBEEFU);
  call_syscall_ctx(SYS_UNKNOWN_NR, 0x00A01001U);
  call_syscall_ctx(SYS_COUNTER_NR, 0x00600000U);
}

/* 3. Cohérence GDTR (limite, alignement, sélecteurs actifs) */
void test_gdt_bounds_and_selectors(void) {
  debug("[test] --- gdt_bounds_and_selectors ---\n");

  test_gdtr_t gdtr;
  read_gdtr(&gdtr);

  uint16_t cs = 0, ds = 0, ss = 0, tr = 0;
  __asm__ volatile(
      "mov %%cs, %0\n"
      "mov %%ds, %1\n"
      "mov %%ss, %2\n"
      "str %3\n"
      : "=r"(cs), "=r"(ds), "=r"(ss), "=r"(tr));

  debug("[test] GDTR base=0x%x limit=%u (entries~%u)\n",
        gdtr.base, gdtr.limit, (uint32_t)((gdtr.limit + 1U) / 8U));
  debug("[test] selectors CS=0x%x DS=0x%x SS=0x%x TR=0x%x\n",
        cs, ds, ss, tr);

  if (gdtr.limit == 0 || ((gdtr.limit + 1U) % 8U) != 0) {
    debug("[test][FAIL] GDTR limit suspecte: %u\n", gdtr.limit);
  }
  if (gdtr.base == 0) {
    debug("[test][FAIL] GDTR base nulle\n");
  }
}

/* 4. Stabilité de pile noyau sur appels répétés */
void test_stacks_and_preemption(void) {
  debug("[test] --- stacks_and_preemption ---\n");

  uint32_t esp_before = 0, esp_after = 0;
  __asm__ volatile("mov %%esp, %0" : "=r"(esp_before));

  for (uint32_t i = 0; i < 64U; i++) {
    call_syscall_ctx(SYS_COUNTER_NR, 0x00000000U);
    __asm__ volatile("nop");
  }

  __asm__ volatile("mov %%esp, %0" : "=r"(esp_after));
  debug("[test] ESP before=0x%x after=0x%x\n", esp_before, esp_after);

  if (esp_before != esp_after) {
    debug("[test][FAIL] dérive de pile détectée\n");
  }
}

/* 5. Sondes destructives (à lancer isolément avec -DENABLE_CRASH_TESTS) */
void test_gdt_invalid_selector_crash(void) {
#if defined(ENABLE_CRASH_TESTS) && defined(CRASH_TEST_GDT)
  debug("[test][CRASH] chargement sélecteur hors GDT (attendu: #GP)\n");
  __asm__ volatile("mov $0xFFF8, %%ax\n"
                   "mov %%ax, %%gs\n"
                   :
                   :
                   : "eax");
#endif
}

void test_paging_isolation_and_user_span(void) {
#if defined(ENABLE_CRASH_TESTS) && defined(CRASH_TEST_PAGING)
  debug("[test][CRASH] lecture zone non mappée 0xa02000 sous pgd_krn (attendu: #PF)\n");
  const volatile uint32_t *probe = (const volatile uint32_t *)0x00A02000U;
  volatile uint32_t sink = *probe;
  (void)sink;
#endif
}

void run_all_tests(void) {
  test_syscall_pointer_guards();
  test_syscall_abi_and_logs();
  test_gdt_bounds_and_selectors();
  test_stacks_and_preemption();

  test_paging_isolation_and_user_span();
  test_gdt_invalid_selector_crash();
}

#endif /* ENABLE_TESTS */

