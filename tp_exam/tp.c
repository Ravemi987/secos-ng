/* GPLv2 (c) Airbus */
#include <debug.h>
#include <cr.h>
#include <intr.h>
#include "asm.h"
#include "gdt.h"
#include "paging.h"
#include "task.h"
#include "utils.h"
#include "syscall.h"
#include "user.h"
#include "carthography.h"
#include "irq.h"

#ifdef ENABLE_TESTS
#include "tests.h"
#endif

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
    debug("\n");

    /* IDT */

    register_irq();
    register_syscall();

#ifdef ENABLE_TESTS
    run_all_tests();
    debug("\n");
#endif
    
    /* Initialisation des taches utilisateurs */

    init_task(tasks, 0, (uint32_t)user1, USTACK_T1_TOP, KSTACK_T1_TOP, (uint32_t)pgd_t1);
    init_task(tasks, 1, (uint32_t)user2, USTACK_T2_TOP, KSTACK_T2_TOP, (uint32_t)pgd_t2);

    print_task_init(0, tasks);
    print_task_init(1, tasks);
    debug("\n");

    /* Activation des interruptions */
    
    force_interrupts_on();
    while(1);
}

