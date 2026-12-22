#ifndef __PAGING_H__
#define __PAGING_H__

#include <debug.h>
#include <pagemem.h>
#include <string.h>

/**
 * @fn print_paging(const char *name, pde32_t *pgd)
 * @brief Affiche les informations de pagination pour une table donnée.
 * 
 * @param[in] name Nom de la table de pagination à afficher.
 * @param[in] pgd Pointeur vers la table de pagination à afficher.
 */
void print_paging(const char *name, pde32_t *pgd);

#endif
