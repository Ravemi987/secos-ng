#ifndef __PAGING_H__
#define __PAGING_H__

#include <debug.h>
#include <pagemem.h>
#include <string.h>

void map_page(pde32_t *pgd, pte32_t *ptb, uint32_t vaddr, uint32_t paddr, uint32_t flags);
pde32_t *init_krn_paging(void);
pde32_t *init_T1_paging(void);
pde32_t *init_T2_paging(void);
void enable_paging(pde32_t *pgd_krn);
void print_paging(const char *name, pde32_t *pgd);

#endif
