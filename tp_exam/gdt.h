#ifndef __GDT_H__
#define __GDT_H__

#include <debug.h>
#include <segmem.h>
#include <string.h>

#define GDT_KRN_CODE   gdt_krn_seg_sel(1)  // 0x08
#define GDT_KRN_DATA   gdt_krn_seg_sel(2)  // 0x10
#define GDT_USR_CODE   gdt_usr_seg_sel(3)  // 0x1B
#define GDT_USR_DATA   gdt_usr_seg_sel(4)  // 0x23
#define GDT_TSS        gdt_krn_seg_sel(5)  // 0x28
#define GDT_SIZE       6

void init_gdtr(seg_desc_t *new_gdt);
seg_desc_t *init_gdt(void);
seg_desc_t *get_gdt(void);
tss_t *get_tss(void);
void update_tss_esp0(uint32_t esp0);

#endif
