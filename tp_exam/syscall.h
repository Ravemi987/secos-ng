/**
 * @file syscall.h
 * @brief Interface des appels système (interruption 0x80).
 * @date 2026-12-22
 * 
 */

#ifndef __SYSCALL_H__
#define __SYSCALL_H__

#include <types.h>
#include <intr.h>

#define SYSCALL_VECTOR      0x80
#define SYS_COUNTER_NR      0

/**
 * @fn void syscall_handler(int_ctx_t *ctx)
 * @brief Aiguille et exécute l'appel système déclenché par l'interruption 0x80.
 *
 * @param[in, out] ctx Contexte d'interruption sauvegardé par le noyau.
 * @return None.
 */
void __regparm__(1) syscall_handler(int_ctx_t *ctx);

void register_syscall(void);

#endif // __SYSCALL_H__
