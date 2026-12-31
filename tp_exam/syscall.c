#include "syscall.h"
#include <debug.h>
#include <types.h>

void __regparm__(1) syscall_handler(int_ctx_t *ctx) {
  // Vérification de l'argument
  if (ctx == NULL) {
    debug("[syscall] null context\n");
    return;
  }

  /* Lecture du numéro d'appel système passé par user.c dans EAX */
  uint32_t nr = ctx->gpr.eax.raw;
  static uint32_t last_counter = 0;

  switch (nr) {
  case SYS_COUNTER_NR: {
    /* Lecture de l'adresse virtuelle ring 3 du compteur passée dans EBX par
     * sys_counter() */
    uint32_t addr = ctx->gpr.ebx.raw;
    const volatile uint32_t *counter = (const volatile uint32_t *)addr;

    if (counter == NULL) {
      debug("[syscall] counter pointer is NULL\n");
      return;
    }

    if ((addr < 0x00900000U) ||
        (addr > (0x00A03000U - sizeof(uint32_t))) ||
        ((addr & 0x3U) != 0)) {
      debug("SYSCALL DENIED: invalid user address %p\n", (void *)addr);
      return;
    }

    /* Déréférencement de la mémoire partagée dans le contexte CR3 actif pour
     * afficher la valeur */
    uint32_t val = *counter;
    if (val != last_counter) {
      debug("[syscall] counter = %u (vaddr=0x%x)\n", val, addr);
      last_counter = val;
    }
    break;
  }
  default:
    debug("[syscall] unknown syscall nr %u\n", nr);
    break;
  }
}


/**
 * @fn void syscall_isr(void)
 * @brief Gestionnaire d'interruption pour l'appel système (interruption 0x80).
 *
 */
void __attribute__((naked)) syscall_isr(void) {
  asm volatile("pusha               \n" // sauvegarde les registres
               "mov %esp, %eax      \n" // passe int_ctx_t * dans %eax
               "call syscall_handler\n" // appelle le handler C
               "popa                \n" // restaure les registres
               "iret                \n" // retourne en Ring 3
  );
}

void register_syscall(void) {
  idt_reg_t idtr;
  get_idtr(idtr);

  // Syscall (interruption 0x80 = 128) : DPL 3 (autorisée depuis le Ring 3)
  build_int_desc(&idtr.desc[0x80], gdt_krn_seg_sel(1), (offset_t)syscall_isr);
  idtr.desc[0x80].dpl = 3;
  idtr.desc[0x80].p = 1;
}
