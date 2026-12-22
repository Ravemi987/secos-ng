/**
 * @file gdt.h
 * @brief Définitions pour la gestion de la GDT (Global Descriptor Table)
 * @date 2026-12-22
 *
 */

#ifndef __GDT_H__
#define __GDT_H__

#include <debug.h>
#include <segmem.h>
#include <string.h>

#define GDT_KRN_CODE gdt_krn_seg_sel(1) // 0x08
#define GDT_KRN_DATA gdt_krn_seg_sel(2) // 0x10
#define GDT_USR_CODE gdt_usr_seg_sel(3) // 0x1B
#define GDT_USR_DATA gdt_usr_seg_sel(4) // 0x23
#define GDT_TSS gdt_krn_seg_sel(5)      // 0x28
#define GDT_LEN 6

extern tss_t tss;

/**
 * @fn init_gdtr(seg_desc_t *new_gdt)
 * @brief Initialise la GDT et la GDTR
 *
 * @param[in, out] new_gdt Pointeur vers la nouvelle GDT à initialiser.
 * @retval None
 *
 */
void init_gdtr(seg_desc_t *new_gdt);

/**
 * @fn init_gdt(void)
 * @brief Initialise la GDT avec les descripteurs de segments nécessaires et
 * retourne un pointeur vers la GDT.
 *
 * @param None
 * @return seg_desc_t* Pointeur vers la GDT initialisée.
 */
seg_desc_t *init_gdt(void);

/**
 * @fn get_gdt(void)
 * @brief Get the gdt object.
 *
 * @return seg_desc_t* Pointeur vers la GDT.
 */
seg_desc_t *get_gdt(void);

/**
 * @fn get_tss(void)
 * @brief Get the tss object
 *
 * @return tss_t* Pointeur vers le TSS.
 */
tss_t *get_tss(void);

/**
 * @fn update_tss_esp0(uint32_t esp0)
 * @brief Met à jour le champ esp0 du TSS.
 *
 * @param esp0 Nouvelle valeur pour esp0.
 */
void update_tss_esp0(uint32_t esp0);

#endif
