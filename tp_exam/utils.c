#include "utils.h"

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

