/* GPLv2 (c) Airbus */
#include <debug.h>
#include "gdt.h"
#include "paging.h"
#include "utils.h"


void userland() {
   debug("Hello World\n");
   asm volatile("hlt");
}


void tp() {
    /* Segmentation */

	seg_desc_t *gdt = init_gdt();

	init_gdtr(gdt);

    set_ds(GDT_KRN_DATA);
    set_es(GDT_KRN_DATA);
    set_fs(GDT_KRN_DATA);
    set_gs(GDT_KRN_DATA);
	set_ss(GDT_KRN_DATA);
	
    set_tr(GDT_TSS);

    /* Pagination */

    pde32_t *pgd_krn = init_krn_paging();
    pde32_t *pgd_t1 = init_T1_paging();
    pde32_t *pgd_t2 = init_T2_paging();

    enable_paging(pgd_krn);

    print_paging("Kernel", pgd_krn);
    print_paging("Task 1", pgd_t1);
    print_paging("Task 2", pgd_t2);

    /* Execution de code en ring 3 */

    fptr32_t target;
    target.offset = (offset_t)userland;
    target.segment = GDT_KRN_CODE;

	farjump(target);
}
