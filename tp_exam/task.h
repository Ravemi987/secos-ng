#ifndef __TASK_H__
#define __TASK_H__

#include <debug.h>
#include <segmem.h>
#include <string.h>
#include <pagemem.h>

typedef struct {
   uint32_t id;
   uint32_t tss_esp0;     // sommet de la pile noyau (pour tss.s0.esp)
   uint32_t kstack_top;   // ESP noyau sauvegardé lors du switch
   pde32_t *pgd;          // PGD propre à la tâche (pour CR3)
   uint32_t entry;        // user1 ou user2
   uint32_t ustack_top;   // sommet de la pile utilisateur
} task_t;

extern task_t tasks[2];

void init_task(task_t *tasks, uint32_t id, uint32_t eip, uint32_t 
               ustack_top, uint32_t kstack_top, uint32_t pgd_addr);

#endif
