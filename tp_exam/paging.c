#include <cr.h>
#include <debug.h>
#include "paging.h"
#include "carthography.h"

/* Fonction faite par l'IA pour un affichage propre des plages contigues en mémoire */
void print_paging(const char *name, pde32_t *pgd) {
    debug("\n=== %s (PGD @ 0x%08x) ===\n", name, (uint32_t)pgd);

    for (uint32_t i = 0; i < 1024; i++) {
        if (!pgd[i].p) continue;

        pte32_t *ptb = (pte32_t *)(pgd[i].addr << 12);
        debug("PGD[%u] -> PTB @ 0x%08x [%s | %s]\n",
              i, (uint32_t)ptb,
              pgd[i].lvl ? "USR" : "KRN",
              pgd[i].rw  ? "RW"  : "RO");

        int in_range = 0;
        uint32_t start_v = 0, start_p = 0, count = 0;
        uint32_t lvl = 0, rw = 0;

        for (uint32_t j = 0; j <= 1024; j++) {
            uint32_t vaddr = (i << 22) | (j << 12);
            uint32_t paddr = (j < 1024) ? ((uint32_t)ptb[j].addr << 12) : 0;

            int same_range = (j < 1024 && ptb[j].p && in_range &&
                              ptb[j].lvl == lvl && ptb[j].rw == rw &&
                              paddr == start_p + count * PAGE_SIZE);

            if (same_range) {
                count++;
                continue;
            }

            // On ferme et on affiche la plage précédente s'il y en avait une
            if (in_range) {
                debug("  0x%08x - 0x%08x -> 0x%08x - 0x%08x  [%s | %s]%s\n",
                    (uint32_t)start_v, (uint32_t)(start_v + count * PAGE_SIZE),
                    (uint32_t)start_p, (uint32_t)(start_p + count * PAGE_SIZE),
                    lvl ? "USR" : "KRN",
                    rw  ? "RW"  : "RO",
                    (start_v == start_p) ? " (ID)" : " (REMAP)");
                in_range = 0;
            }

            // On ouvre une nouvelle plage si l'entrée courante est présente
            if (j < 1024 && ptb[j].p) {
                in_range = 1;
                start_v = vaddr;
                start_p = paddr;
                lvl = ptb[j].lvl;
                rw  = ptb[j].rw;
                count = 1;
            }
        }
    }
}

void map_page(pde32_t *pgd, pte32_t *ptb, uint32_t vaddr, uint32_t paddr, uint32_t flags) {
    uint32_t pgd_idx = pd32_get_idx(vaddr);
    uint32_t ptb_idx = pt32_get_idx(vaddr);

    // Si l'entree de la PGD est vide on la lie à la PTB avec les droits USR  (pour ne pas bloquer toute la PTB)
    if (!pgd[pgd_idx].p) {
        pg_set_entry(&pgd[pgd_idx], PG_USR|PG_RW, page_get_nr(ptb));   // pg_set_entry met déjà le flag PG_P.
    }

    // On mappe la page physique dans la PTB
    pg_set_entry(&ptb[ptb_idx], flags, page_get_nr(paddr));
}

/**
 * @fn identity_map(pde32_t *pgd, pte32_t *ptb, uint32_t start, uint32_t end, uint32_t flags)
 * @brief Effectue un mappage d'identité pour une plage d'adresses mémoire. 
 * 
 * @param[in, out] pgd Pointeur vers la table de pagination.
 * @param[in, out] ptb Pointeur vers la table de pages.
 * @param[in] start Adresse de départ de la plage.
 * @param[in] end Adresse de fin de la plage.
 * @param[in] flags Drapeaux de configuration pour la page. 
 */
static void identity_map(pde32_t *pgd, pte32_t *ptb, uint32_t start, uint32_t end, uint32_t flags) {
    for (uint32_t addr = start; addr < end; addr += PAGE_SIZE) {
        map_page(pgd, ptb, addr, addr, flags);
    }
}

pde32_t *init_krn_paging(void) {
    pde32_t *pgd_krn = (pde32_t *)PGD_KRN_ADDR;
    pte32_t *ptb0 = (pte32_t *)(PTB_KRN_START + 0 * PAGE_SIZE);
    pte32_t *ptb1 = (pte32_t *)(PTB_KRN_START + 1 * PAGE_SIZE);
    pte32_t *ptb2 = (pte32_t *)(PTB_KRN_START + 2 * PAGE_SIZE);

    memset(pgd_krn, 0, PAGE_SIZE);
    memset(ptb0, 0, PAGE_SIZE);
    memset(ptb1, 0, PAGE_SIZE);
    memset(ptb2, 0, PAGE_SIZE);

    // 0 - 4 Mo (ptb0) : noyau
    identity_map(pgd_krn, ptb0, KERNEL_MEM_START, KERNEL_MEM_END + 1, PG_KRN | PG_RW);
    
    // 4 - 8 Mo (ptb1) : pgd/ptb noyau, pgd/ptb t1, pile noyau t1, pile noyau t2
    identity_map(pgd_krn, ptb1, KSTACK_T1_BASE, KSTACK_T2_TOP , PG_KRN | PG_RW); // 0x00500000 à 0x00502000 (piles noyaux)
    identity_map(pgd_krn, ptb1, PGD_KRN_ADDR, PTB_KRN_START + 3 * PAGE_SIZE , PG_KRN | PG_RW); // 0x00600000 à 0x00604000 (PGD/PTB noyau)
    identity_map(pgd_krn, ptb1, PGD_T1_ADDR, PTB_T1_START + 3 * PAGE_SIZE , PG_KRN | PG_RW); // 0x00700000 à 0x00704000 (PGD/PTB T1)

    // 8 - 12 Mo (ptb2) : pgd/ptb T2
    identity_map(pgd_krn, ptb2, PGD_T2_ADDR, PTB_T2_START + 3 * PAGE_SIZE, PG_KRN | PG_RW); // 0x00800000 à 0x00804000 (PGD/PTB T2)

    return pgd_krn;
}

/**
 * @fn init_task_paging(uint32_t pgd_addr, uint32_t ptb_start, uint32_t ustack_base, uint32_t ustack_top, uint32_t shared_vaddr)
 * @brief Initialise la pagination pour une tâche utilisateur.
 * 
 * @param[in] pgd_addr Adresse de la table de pagination.
 * @param[in] ptb_start Adresse de départ de la table de pages.
 * @param[in] ustack_base Base de la pile utilisateur.
 * @param[in] ustack_top Sommet de la pile utilisateur.
 * @param[in] shared_vaddr Adresse virtuelle de la page partagée.
 * @return pde32_t* Pointeur vers la table de pagination initialisée.
 */
static pde32_t *init_task_paging(uint32_t pgd_addr, uint32_t ptb_start, 
                         uint32_t ustack_base, uint32_t ustack_top, uint32_t shared_vaddr) {
    pde32_t *pgd = (pde32_t *)pgd_addr;
    pte32_t *ptb0 = (pte32_t *)(ptb_start + 0 * PAGE_SIZE);
    pte32_t *ptb1 = (pte32_t *)(ptb_start + 1 * PAGE_SIZE);
    pte32_t *ptb2 = (pte32_t *)(ptb_start + 2 * PAGE_SIZE);

    memset(pgd, 0, PAGE_SIZE);
    memset(ptb0, 0, PAGE_SIZE);
    memset(ptb1, 0, PAGE_SIZE);
    memset(ptb2, 0, PAGE_SIZE);

    // 0 - 4 Mo (ptb0) : noyau
    identity_map(pgd, ptb0, KERNEL_MEM_START, KERNEL_MEM_END + 1, PG_KRN | PG_RW);
    
    // 4 - 8 Mo (ptb1) : user, pgd/ptb noyau, pgd/ptb t1, pile noyau t1, pile noyau t2
    identity_map(pgd, ptb1, USER_MEM_START, USER_MEM_START + PAGE_SIZE , PG_USR | PG_RW); // 0x00400000 à 0x00401000 (espace user)
    identity_map(pgd, ptb1, KSTACK_T1_BASE, KSTACK_T2_TOP , PG_KRN | PG_RW); // 0x00500000 à 0x00502000 (piles noyaux)
    identity_map(pgd, ptb1, PGD_KRN_ADDR, PTB_KRN_START + 3 * PAGE_SIZE , PG_KRN | PG_RW); // 0x00600000 à 0x00604000 (PGD/PTB noyau)
    identity_map(pgd, ptb1, PGD_T1_ADDR, PTB_T1_START + 3 * PAGE_SIZE , PG_KRN | PG_RW); // 0x00700000 à 0x00704000 (PGD/PTB T1)
    
    // 8 - 12 Mo (ptb2) : pgd/ptb T2, piles user T1, page / adresses virtuelles partagées 
    identity_map(pgd, ptb2, PGD_T2_ADDR, PTB_T2_START + 3 * PAGE_SIZE, PG_KRN | PG_RW); // 0x00800000 à 0x00804000 (PGD/PTB T2)
    identity_map(pgd, ptb2, ustack_base, ustack_top, PG_USR | PG_RW); // Pile de la task user
    map_page(pgd, ptb2, shared_vaddr, SHARED_PAGE_PHYS, PG_USR | PG_RW); // Page partagée
    
    return pgd;

}

pde32_t *init_T1_paging(void) {
    return init_task_paging(PGD_T1_ADDR, PTB_T1_START, USTACK_T1_BASE, USTACK_T1_TOP, SHARED_PAGE_VADDR_T1);
}

pde32_t *init_T2_paging(void) {
    return init_task_paging(PGD_T2_ADDR, PTB_T2_START, USTACK_T2_BASE, USTACK_T2_TOP, SHARED_PAGE_VADDR_T2);
}

void enable_paging(pde32_t *pgd_krn) {
    set_cr3((uint32_t)pgd_krn);
    set_cr0(get_cr0() | CR0_PG);
}
