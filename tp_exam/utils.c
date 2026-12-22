#include "utils.h"


/* Pagination */


/* Affiche une plage de pages contigues */
static void print_range(uint32_t start_v, uint32_t start_p, uint32_t count,
                        uint32_t lvl, uint32_t rw) {
    uint32_t size = count * PAGE_SIZE;
    debug("  0x%08x - 0x%08x -> 0x%08x - 0x%08x  [%s | %s]%s\n",
          start_v, start_v + size,
          start_p, start_p + size,
          lvl ? "USR" : "KRN",
          rw  ? "RW"  : "RO",
          (start_v == start_p) ? " (ID)" : " (REMAP)");
}

/* Parcourt une PTB et regroupe les pages qui se suivent */
static void print_ptb(uint32_t pgd_idx, pte32_t *ptb) {
    int in_range = 0;
    uint32_t start_v = 0, start_p = 0, count = 0, lvl = 0, rw = 0;

    for (uint32_t j = 0; j < 1024; j++) {
        if (!ptb[j].p) {
            if (in_range) {
                print_range(start_v, start_p, count, lvl, rw);
                in_range = 0;
            }
            continue;
        }

        uint32_t vaddr = (pgd_idx << 22) | (j << 12);
        uint32_t paddr = (uint32_t)ptb[j].addr << 12;

        if (in_range && ptb[j].lvl == lvl && ptb[j].rw == rw &&
            paddr == start_p + count * PAGE_SIZE) {
            count++;
        } else {
            if (in_range)
                print_range(start_v, start_p, count, lvl, rw);
            in_range = 1;
            start_v = vaddr;
            start_p = paddr;
            lvl = ptb[j].lvl;
            rw  = ptb[j].rw;
            count = 1;
        }
    }

    // Dernière plage si elle touche la fin de la table
    if (in_range)
        print_range(start_v, start_p, count, lvl, rw);
}

/* Point d'entrée : parcourt le PGD */
void print_paging(const char *name, pde32_t *pgd) {
    debug("\n=== %s (PGD @ 0x%08x) ===\n", name, (uint32_t)pgd);

    for (uint32_t i = 0; i < 1024; i++) {
        if (!pgd[i].p) continue;
        pte32_t *ptb = (pte32_t *)((uint32_t)pgd[i].addr << 12);

        debug("PGD[%u] -> PTB @ 0x%08x [%s | %s]\n",
              i, (uint32_t)ptb,
              pgd[i].lvl ? "USR" : "KRN",
              pgd[i].rw  ? "RW"  : "RO");
        print_ptb(i, ptb);
    }
}


/* Tasks */


void print_task_init(uint32_t id, task_t *tasks) {
    task_t *t = &tasks[id];
    uint32_t *sp = (uint32_t *)t->kstack_top;

    debug("=== Task %u ===\n", id);
    debug("  pgd        = 0x%08x\n", (unsigned int)t->pgd);

    debug("  tss_esp0   = 0x%08x\n", t->tss_esp0);
    debug("  kstack_top = 0x%08x (diff = %d octets, attendu: 52)\n",
          t->kstack_top, (int)(t->tss_esp0 - t->kstack_top));

    debug("  --- Contenu de la pile (de sp vers tss_esp0) ---\n");
    debug("  pusha[0..7] : 0x%x .. 0x%x (attendu: 0)\n", sp[0], sp[7]);
    debug("  EIP         : 0x%08x\n", sp[8]);
    debug("  CS          : 0x%08x\n", sp[9]);
    debug("  EFLAGS      : 0x%08x (IF=%d)\n", sp[10], (sp[10] >> 9) & 1);
    debug("  ESP (user)  : 0x%08x\n", sp[11]);
    debug("  SS          : 0x%08x\n", sp[12]);
}
