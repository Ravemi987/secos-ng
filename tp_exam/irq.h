/**
 * @file irq.h
 * @brief Déclaration des fonctions de gestion des interruptions matérielles
 * (IRQ)
 * @date 2026-12-22
 *
 */

#ifndef __IRQ_H__
#define __IRQ_H__

#include "task.h"
#include <debug.h>
#include <string.h>

/**
 * @fn void register_irq(void)
 * @brief Enregistre le gestionnaire d'interruption pour l'IRQ0 (horloge) dans
 * la table des descripteurs d'interruptions (IDT).
 *
 */
void register_irq(void);

#endif
