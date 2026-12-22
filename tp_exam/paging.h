/**
 * @file paging.h
 * @brief Définitions pour la gestion de la pagination mémoire dans le projet.
 * @date 2026-12-22
 * 
 */

#ifndef __PAGING_H__
#define __PAGING_H__

#include <debug.h>
#include <pagemem.h>
#include <string.h>

/**
 * @fn map_page(pde32_t *pgd, pte32_t *ptb, uint32_t vaddr, uint32_t paddr, uint32_t flags)
 * @brief Mappe une page mémoire virtuelle à une page mémoire physique dans la table de pagination.
 * 
 * @param[in, out] pgd Pointeur vers la table de pagination du noyau.
 * @param[in, out] ptb Pointeur vers la table de pages du noyau.
 * @param[in] vaddr Adresse virtuelle de la page à mapper.
 * @param[in] paddr Adresse physique de la page à mapper.
 * @param[in] flags Drapeaux de configuration pour la page.
 */
void map_page(pde32_t *pgd, pte32_t *ptb, uint32_t vaddr, uint32_t paddr, uint32_t flags);

/**
 * @fn identity_map(pde32_t *pgd, pte32_t *ptb, uint32_t start, uint32_t end, uint32_t flags)
 * @brief Effectue un identity mapping pour une plage d'adresses mémoire.
 * 
 * @return pde32_t* 
 */
pde32_t *init_krn_paging(void);

/**
 * @fn init_task_paging(uint32_t pgd_addr, uint32_t ptb_start, uint32_t ustack_base, uint32_t ustack_top, uint32_t shared_vaddr)
 * @brief Initialise la pagination pour une tâche utilisateur.
 * 
 * @return pde32_t* 
 */
pde32_t *init_T1_paging(void);

/**
 * @fn init_T2_paging(void)
 * @brief Initialise la pagination pour la deuxième tâche utilisateur.
 * 
 * @return pde32_t* 
 */
pde32_t *init_T2_paging(void);

/**
 * @fn enable_paging(pde32_t *pgd_krn)
 * @brief Active la pagination en configurant le registre CR3 et en activant le bit PG dans le registre CR0.
 * 
 * @param[in, out] pgd_krn Pointeur vers la table de pagination du noyau.
 */
void enable_paging(pde32_t *pgd_krn);

/**
 * @fn print_paging(const char *name, pde32_t *pgd)
 * @brief Affiche les informations de pagination pour une table donnée.
 * 
 * @param[in] name Nom de la table de pagination à afficher.
 * @param[in] pgd Pointeur vers la table de pagination à afficher.
 */
void print_paging(const char *name, pde32_t *pgd);

#endif
