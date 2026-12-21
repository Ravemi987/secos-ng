Non, ce n'est **pas très compliqué** — c'est même très abordable si tu as bien compris les TPs précédents, car **environ 80 % du projet est un assemblage direct de ce que tu as déjà fait** (GDT/TSS du TP3, pagination + aliasing du TP4, syscalls Ring 3 du TP5).

### Ce que tu connais déjà vs ce qui est vraiment nouveau

| Brique du projet | Déjà vu en TP ? | Niveau de difficulté |
| --- | --- | --- |
| GDT (Ring 0 / Ring 3) + TSS (`ss0`, `esp0`) | Oui (TP3/TP5) | Facile (tu l'as déjà) |
| Pagination (PGD/PTB, identity mapping) | Oui (TP4) | Moyen (il faut gérer 3 PGD : noyau, T1, T2) |
| Mémoire partagée (1 page phys → 2 adresses virt) | Oui (TP4 Q8) | Facile (même principe d'aliasing) |
| Syscall `int 0x80` (`sys_counter(uint32_t *counter)`) | Oui (TP5) | Facile (même mécanisme que `int $48`) |
| **Changement de contexte sur IRQ0 (horloge, int 32)** | **Nouveau** | **Le vrai cœur du projet** |
| **Section `.user` dans `linker.lds`** | **Nouveau** | Moyen (bien guidé dans les astuces)

 |

La **vraie nouveauté** du projet, c'est **l'ordonnancement préemptif sur l'IRQ0 (interruption 32)** :

1. Sauvegarder le contexte de la tâche courante (registres + `esp` noyau) sur sa pile noyau.
2. Changer de tâche (`T1` ↔ `T2`).
3. Mettre à jour **`CR3`** (pour changer de PGD) et **`tss.s0.esp`** (pour pointer vers le sommet de la pile noyau de la nouvelle tâche).
4. Restaurer l'`esp` noyau et les registres de la nouvelle tâche, puis faire `iret`.
5. **Le premier lancement d'une tâche** : forger artificiellement un contexte d'interruption initial (`SS`, `ESP`, `EFLAGS` avec `IF=1`, `CS`, `EIP`) au sommet de sa pile noyau pour que le premier `iret` démarre directement `user1()` ou `user2()` en Ring 3.



---

### Comment bien structurer ton code

Oui, faire des **fonctions utilitaires propres** est une très bonne idée. En revanche, pour le noyau (surtout pour le TSS, la GDT, les PGD/PTB et le tableau des tâches), **quelques variables globales `static` sont non seulement normales, mais quasi indispensables** : l'IRQ0 et le syscall `int 0x80` sont des interruptions matérielles/logicielles qui ne reçoivent aucun argument de ton `main` — elles ont besoin d'accéder à la tâche courante et au TSS.

Tu peux découper ton projet en quelques fichiers/modules clairs :

* **`gdt.c` / `gdt.h`** : initialisation de la GDT (Ring 0, Ring 3, TSS) et fonction `update_tss_esp0(uint32_t esp0)`.
* **`paging.c` / `paging.h`** :
* des helpers propres pour mapper une page : `map_page(pde32_t *pgd, pte32_t *ptb, uint32_t vaddr, uint32_t paddr, uint32_t flags)` ;
* création du PGD noyau et des PGD de T1 / T2.


* **`syscall.c` / `syscall.h`** : `syscall_isr` sur l'interruption `0x80` (`dpl = 3`), `syscall_handler` (pense à vérifier que le pointeur utilisateur `counter` est bien valide !) et la fonction user `sys_counter(uint32_t *counter)`.


* **`task.c` / `task.h`** (ou `sched.c`) :
* une struct `task_t` contenant au minimum :
```c
typedef struct {
   uint32_t id;
   uint32_t kstack_top;   // sommet de la pile noyau (pour tss.s0.esp)
   uint32_t k_esp;        // ESP noyau sauvegardé lors du switch
   pde32_t *pgd;          // PGD propre à la tâche (pour CR3)
   uint32_t entry;        // user1 ou user2
   uint32_t ustack_top;   // sommet de la pile utilisateur
} task_t;

```


* un tableau `static task_t tasks[2];` et un pointeur/index `current_task`.
* le gestionnaire `irq0_handler` (interruption 32) qui fait le switch.


* **`user.c`** (avec `__attribute__((section(".user")))` sur `user1`, `user2` et `sys_counter`) : très court, avec la boucle du compteur dans `user1()` et l'appel à `sys_counter()` dans `user2()`.



---

### Par quoi commencer (ordre recommandé)

1. **Poser la cartographie mémoire sur papier / dans un `.md`** (tu pourras même la rendre en bonus) :


* Où vit le noyau (ex: `0x00000000` – `0x00400000`).
* Où vivent les sections `.user` (ex: à partir de `0x00400000` = 4 Mo, alignées sur une entrée de PGD).


* Où sont les PGD/PTB de chaque tâche (chacun aligné sur 4 Ko).
* Où sont les 2 piles noyau (4 Ko chacune) et les 2 piles user (4 Ko chacune).


* Où est la page physique partagée (4 Ko) et ses **deux adresses virtuelles différentes** pour T1 et T2.




2. **Mettre en place `linker.lds`** avec la section `.user` (en t'inspirant de `include/mbi.h` et `core/start.c` comme indiqué dans le README).


3. **Faire tourner `user1()` seule en Ring 3** avec la pagination activée (PGD de T1, `lvl = 1` sur le code/pile user et la page partagée, `lvl = 0` sur le noyau) + le syscall `int 0x80` qui affiche un compteur.
4. **Ajouter `user2()` et la page partagée**, en testant d'abord `user2()` toute seule (en s'assurant que les deux adresses virtuelles distinctes pointent bien vers la même page physique).
5. **Ajouter enfin le scheduler sur l'IRQ0 (interruption 32)** pour basculer entre T1 et T2 à chaque tick d'horloge (et n'oublie pas d'acquitter le PIC avec `outb(0x20, 0x20)` dans ton handler d'IRQ0, sinon l'horloge ne se redéclenchera jamais !).

(Un dernier détail à ne pas oublier avant le `sti` : pense à initialiser la branche git `exam` depuis un clone tout neuf comme conseillé dans le README pour que ton `git format-patch` soit propre.)

Si tu veux, on peut commencer dès maintenant par poser ta **cartographie mémoire complète** ensemble !





Maintenant que ta **cartographie mémoire** est posée et que la **section `.user` est prête dans `linker.lds`**, tu peux avancer dans cet ordre très simple (en testant à chaque étape pour éviter de déboguer 5 choses en même temps) :

1. **Vérifier le linker**
Fais un `make`, puis lance `nm kernel.elf | grep -E "user1|user2|__user_"` pour confirmer que tes fonctions marquées `__attribute__((section(".user")))` démarrent bien à **`0x00400000`**.
2. **Coder la GDT et le TSS (`gdt.c`)**
Mets en place tes 6 entrées *flat* (NULL, Code/Data Ring 0, Code/Data Ring 3, TSS) et une fonction `update_tss_esp0(uint32_t esp0)` qui met à jour `tss.s0.esp`.
3. **Coder la pagination (`paging.c`)**
Écris une fonction utilitaire `map_page(pde32_t *pgd, pte32_t *ptb, uint32_t vaddr, uint32_t paddr, uint32_t flags)` puis initialise tes 3 espaces selon ta cartographie :
* **PGD Noyau** (`0x00600000`) : identity map `0–4 Mo`, `0x00500000` (piles noyau), et tes tables PGD/PTB en `lvl = 0`.
* **PGD T1** (`0x00700000`) : tout le noyau en `lvl = 0`, `.user` (`0x00400000`) et pile user T1 (`0x00900000`) en `lvl = 1`, et **`0x00B00000 → 0x00A00000`** en `lvl = 1`.
* **PGD T2** (`0x00800000`) : tout le noyau en `lvl = 0`, `.user` (`0x00400000`) et pile user T2 (`0x00901000`) en `lvl = 1`, et **`0x00C00000 → 0x00A00000`** en `lvl = 1`.
*(Active ensuite `CR3` avec le PGD Noyau, puis `CR0.PG = 1`.)*


4. **Ajouter le syscall `int 0x80` (`syscall.c`)**
Installe l'interruption `0x80` avec `dpl = 3`, écris `sys_counter(uint32_t *counter)` (en `.user`) et le handler noyau qui affiche la valeur pointée via `debug()`.
5. **Faire tourner `user1()` toute seule, puis `user2()` toute seule**
Charge le PGD de T1, `tss.s0.esp = 0x00501000`, et fais un `iret` vers `user1()` avec `ESP = 0x00901000`. Une fois que ça tourne sans `#PF`, teste `user2()` de la même façon.
6. **Ajouter le scheduler sur IRQ0 (interruption 32)**
* Prépare le contexte initial (`SS`, `ESP`, `EFLAGS` avec `IF = 1`, `CS`, `EIP`) au sommet de `kstack_t1` (`0x00501000`) et `kstack_t2` (`0x00502000`).
* Dans le handler d'IRQ0 : acquitte le PIC (`outb(0x20, 0x20)`), sauvegarde `ESP` noyau de la tâche courante, bascule sur l'autre tâche, change `CR3`, mets à jour `tss.s0.esp`, restaure l'`ESP` noyau de la nouvelle tâche et fais `iret`.



Si tu veux, on peut passer tout de suite à l'étape 3 : **écrire la fonction `map_page` et l'initialisation de tes 3 PGD**.