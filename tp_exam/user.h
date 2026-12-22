/**
 * @file user.h
 * @brief Déclarations des tâches utilisateur (ring 3) et de l'interface d'appel système.
 */

#ifndef __USER_H__
#define __USER_H__

#include <types.h>

/**
 * @brief Attribut plaçant une fonction ou donnée dans la section utilisateur (.user).
 */
#define __user __attribute__((section(".user")))

/**
 * @fn void sys_counter(uint32_t *counter)
 * @brief Déclenche l'appel système (interruption logicielle 0x80) depuis le ring 3.
 *
 * @param[in] counter Adresse virtuelle (ring 3) pointant vers un uint32_t partagé.
 * @return None.
 *
 */
void sys_counter(uint32_t *counter);

/**
 * @fn void user1(void)
 * @brief Tâche utilisateur 1 (ring 3) : écrit et incrémente le compteur partagé.
 *
 * @return None.
 *
 */
void user1(void);

/**
 * @fn void user2(void)
 * @brief Tâche utilisateur 2 (ring 3) : demande l'affichage du compteur partagé.
 *
 * @return None.
 *
 */
void user2(void);

#endif
