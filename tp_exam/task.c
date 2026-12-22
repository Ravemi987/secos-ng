#include "task.h"
#include "gdt.h"


task_t tasks[2];

/*
 * Pour que la première fois que IRQ0 bascule sur T1 ou T2 et que le 'popa; iret;' du handler d'interruption (irq0_isr)
 * lance directement user1() ou user2() en ring3, il faut pré-remplir le haut de kstack de chaque tâche pour faire
 * comme si elle venait d'être interrompue en Ring 3.
 * 
 * Rappel de la struct :
 * 
 * typedef struct {
 *  uint32_t id;
 *  uint32_t tss_esp0;     // sommet de la pile noyau (pour tss.s0.esp)
 *  uint32_t kstack_top;   // ESP noyau sauvegardé lors du switch
 *  pde32_t *pgd;          // PGD propre à la tâche (pour CR3)
 *  uint32_t entry;        // user1 ou user2
 *  uint32_t ustack_top;   // sommet de la pile utilisateur
 * } task_t;
 */
void init_task(task_t *tasks, uint32_t id, uint32_t eip, uint32_t 
               ustack_top, uint32_t kstack_top, uint32_t pgd_addr) {

    uint32_t *sp = (uint32_t *)kstack_top;  // haut de la pile noyau

    uint32_t user_cs = GDT_USR_CODE;    // sélecteur code ring 3
    uint32_t user_ss = GDT_USR_DATA;    // sélecteur stack ring 3
    uint32_t eflags;

    asm volatile("pushfl ; pop %0" : "=r" (eflags));    // on récupère elfags
    eflags |= EFLAGS_IF;    // laisser les interruptions activées en ring 3

    // On initialise l'état de la pile en pushant les valeurs de départ : SS, ESP, EFLAGS, CS, EIP 
    *(--sp) = user_ss;
    *(--sp) = ustack_top;   // pile user vierge
    *(--sp) = eflags;
    *(--sp) = user_cs;
    *(--sp) = eip;

    // Contexte sauvegardé par pusha : on met à 0 eax, ecx, edx, ebx, esp, ebp, esi, edi
    for (int i = 0; i < 8; i++) {
        *(--sp) = 0;
    }

    tasks[id].pgd = (pde32_t *)pgd_addr;
    tasks[id].kstack_top = (uint32_t)sp;    // on sauvegarde esp lors du switch
    tasks[id].tss_esp0 = kstack_top;        // on sauvegarde kstack_top et pas esp car après popa;iret la pile noyau sera vide
    tasks[id].entry = eip;
    tasks[id].ustack_top = ustack_top;
}
