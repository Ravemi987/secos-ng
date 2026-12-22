#include "gdt.h"

/** TSS structure */
static tss_t tss;
/** GDT array */
static seg_desc_t gdt[7] __attribute__((aligned(8)));

/**
 * @fn add_seg_desc(seg_desc_t *desc_ptr, uint32_t type, uint32_t dpl)
 * @brief Ajoute un descripteur de segment à la GDT.
 * 
 * @param[in, out] desc_ptr Pointeur vers l'emplacement où le descripteur de segment sera ajouté dans la GDT.
 * @param[in] type Type du segment (code, données, etc.).
 * @param[in] dpl Niveau de privilège du segment.
 */
static void add_seg_desc(seg_desc_t *desc_ptr, uint32_t type, uint32_t dpl) {
    memset(desc_ptr, 0, sizeof(seg_desc_t));

    desc_ptr->limit_1 = 0xFFFF;
    desc_ptr->limit_2 = 0xF;
    desc_ptr->base_1 = 0;
    desc_ptr->base_2 = 0;
    desc_ptr->base_3 = 0;
    desc_ptr->type = type;
    desc_ptr->s = 1;
    desc_ptr->dpl = dpl;
    desc_ptr->p = 1;
    desc_ptr->avl = 0;
    desc_ptr->l = 0;
    desc_ptr->d = 1;
    desc_ptr->g = 1;
}

/**
 * @fn add_tss_seg_desc(seg_desc_t *desc_ptr)
 * @brief Ajoute un descripteur de segment TSS (Task State Segment) à la GDT. 
 * 
 * @param[in, out] desc_ptr Pointeur vers l'emplacement où le descripteur de segment TSS sera ajouté dans la GDT.
 */
static void add_tss_seg_desc(seg_desc_t *desc_ptr) {
    // On initialise le descripteur TSS à zéro et on configure les champs nécessaires pour le TSS.
    memset(desc_ptr, 0, sizeof(desc_ptr));
    memset(&tss, 0, sizeof(tss));

    tss.s0.ss = GDT_KRN_DATA;
    tss.s0.esp = 0x00501000;    // Initialisation

    uint32_t tss_base = (uint32_t)&tss;
    uint32_t tss_limit = (sizeof(tss_t) - 1);

    desc_ptr->base_1 = tss_base & 0xFFFF;
    desc_ptr->base_2 = (tss_base >> 16) & 0xFF;
    desc_ptr->base_3 = (tss_base >> 24) & 0xFF;
    desc_ptr->limit_1 = tss_limit & 0xFFFF;
    desc_ptr->limit_2 = (tss_limit >> 16) & 0xF;
    desc_ptr->s = 0;
    desc_ptr->dpl = 0;
    desc_ptr->type = 0x9;
    desc_ptr->p = 1;
}

void init_gdtr(seg_desc_t *new_gdt) {
    gdt_reg_t new_gdtr;
    new_gdtr.limit = (sizeof(seg_desc_t) * GDT_LEN) - 1;
    new_gdtr.desc = new_gdt;
    new_gdtr.addr = (offset_t)new_gdt;

    set_gdtr(new_gdtr);
}

seg_desc_t *init_gdt(void) {
    memset(&gdt[0], 0, sizeof(seg_desc_t)); // Première entrée à NULL

    add_seg_desc(&gdt[1], 0xA, 0);  // Code Noyau
    add_seg_desc(&gdt[2], 0x2, 0);  // Donnees Noyau
    add_seg_desc(&gdt[3], 0xA, 3);  // Code User
    add_seg_desc(&gdt[4], 0x2, 3);  // Donnees User
    add_tss_seg_desc(&gdt[5]);      // TSS

    return gdt;
}

seg_desc_t *get_gdt(void) {
    return gdt;
}

tss_t *get_tss(void) {
    return &tss;
}

void update_tss_esp0(uint32_t esp0) {
    tss.s0.esp = esp0;
}
