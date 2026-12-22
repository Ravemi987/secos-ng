#include "irq.h"
#include "gdt.h"
#include <cr.h>
#include <intr.h>
#include <io.h>

int current_task = -1;

/**
 * @fn uint32_t irq0_handler(uint32_t current_esp)
 * @brief Gestionnaire d'interruption pour l'IRQ0 (horloge). Cette fonction est
 * appelée par l'ISR de l'IRQ0 et effectue le changement de contexte entre les
 * tâches.
 *
 * @param[in] current_esp L'adresse de la pile noyau de la tâche actuellement
 * interrompue.
 * @return L'adresse de la pile noyau de la tâche suivante à exécuter.
 */
uint32_t __regparm__(1) irq0_handler(uint32_t current_esp) {
  outb(0x20, 0x20);

  int next;

  if (current_task == -1) {
    next = 0; // Premier tick, on lance T1
  } else {
    tasks[current_task].kstack_top =
        current_esp; // On sauvegarde l'ESP noyau actuel de la tache interrompue
    next = (current_task + 1) % 2;
  }

  current_task = next;

  // Mise à jour du TSS pour la prochaine interruption depuis le ring 3
  tss.s0.esp = tasks[next].tss_esp0;

  // Changement d'espace d'adressage
  set_cr3((uint32_t)tasks[next].pgd);

  // Renvoi l'ESP noyau de la nouvelle tache (dans %eax)
  return tasks[next].kstack_top;
}

/**
 * @fn void irq0_isr(void)
 * @brief Gestionnaire d'interruption pour l'IRQ0 (horloge).
 *
 */
void __attribute__((naked)) irq0_isr(void) {
  asm volatile(
      "pusha              \n" // sauvegarde les 8 registres généraux
      "mov %esp, %eax     \n" // passe current_esp en argument (regparm(1) =
                              // %eax)
      "call irq0_handler  \n" // %eax contient le nouveau kstack_top au retour
      "mov %eax, %esp     \n" // bascule sur la pile noyau de la tâche suivante
      "popa               \n" // restaure ses 8 registres
      "iret               \n" // dépile EIP, CS, EFLAGS, ESP, SS -> Ring 3
  );
}

void register_irq(void) {
  idt_reg_t idtr;
  get_idtr(idtr);

  // IRQ0 (horloge, interruption 32) : DPL 0 (appelée par le matériel, pas par
  // le user)
  build_int_desc(&idtr.desc[32], gdt_krn_seg_sel(1), (offset_t)irq0_isr);
  idtr.desc[32].dpl = 0;
  idtr.desc[32].p = 1;
}
