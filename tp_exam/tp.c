/* GPLv2 (c) Airbus */
#include <debug.h>
#include "gdt.h"

void userland() {
   debug("Hello World\n");
   asm volatile("hlt");
}


void tp() {
	seg_desc_t *gdt = init_gdt();

	init_gdtr(gdt);

    set_ds(GDT_KRN_DATA);
    set_es(GDT_KRN_DATA);
    set_fs(GDT_KRN_DATA);
    set_gs(GDT_KRN_DATA);
	set_ss(GDT_KRN_DATA);
	
    set_tr(GDT_TSS);

	fptr32_t target;
    target.offset = (offset_t)userland;
    target.segment = GDT_KRN_CODE;

	farjump(target);
}
