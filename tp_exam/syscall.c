#include <debug.h>
#include <types.h>
#include "syscall.h"

void __regparm__(1) syscall_handler(int_ctx_t *ctx)
{
    // Vérification de l'argument
    if (ctx == NULL) {
        debug("[syscall] null context\n");
        return;
    }

    /* Lecture du numéro d'appel système passé par user.c dans EAX */
    uint32_t nr = ctx->gpr.eax.raw;
    uint32_t *counter;
    static uint32_t last_counter = 0;

    switch (nr)
    {
        case SYS_COUNTER_NR:
            /* Lecture de l'adresse virtuelle ring 3 du compteur passée dans EBX par sys_counter() */
            counter = (uint32_t *)ctx->gpr.ebx.raw;

            if (counter == NULL) {
            debug("[syscall] counter pointer is NULL\n");
            return;
            }   

            /* Déréférencement de la mémoire partagée dans le contexte CR3 actif pour afficher la valeur */
            if (*counter != last_counter) {
                debug("[syscall] counter = %u (vaddr=0x%x)\n", *counter, (uint32_t)counter);
                last_counter = *counter;
            }

            break;
        default:
            debug("[syscall] unknown syscall nr %u\n", nr);
            break;
    }
}

void __attribute__((naked)) syscall_isr(void) {
    asm volatile(
        "pusha               \n" // sauvegarde les registres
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
    idtr.desc[0x80].p   = 1;
}
