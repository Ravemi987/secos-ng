# TP Exam SecOS (`tp_exam`)

Notes de rendu pour la cartographie mémoire, la suite de tests et les commandes de lancement sous QEMU.

## 1. Rappels

* Taille d'une table (PGD / PTB) : $1024 \times 4\text{ octets} = 4096\text{ octets}$ (`0x1000`).
* RAM disponible : 128 Mo (`0x100000` = 1 Mo, `0x8000000` = 128 Mo), plage `0x00000000` – `0x07FFFFFF`.
* Format d'un sélecteur de segment :

```text
 15                                    3   2   1  0
+---------------------------------------+---+------+
|           Index (13 bits)             |TI | RPL  |
+---------------------------------------+---+------+
```

## 2. Segmentation (GDT)

Modèle flat : `G = 1` (pages de 4 Ko), `Base = 0x00000000`, `Limit = 0xFFFFF` ($1\text{ Mo} \times 4\text{ Ko} = 4\text{ Go}$).

| Index | Rôle | Droits / Type | Sélecteur |
| :---: | :--- | :--- | :--- |
| 0 | `NULL` | — | `0x00` |
| 1 | Code noyau (32 bits, Flat, Ring 0) | `RX` | `(1 << 3) \| 0` (`0x08`) |
| 2 | Données noyau (32 bits, Flat, Ring 0) | `RW` | `(2 << 3) \| 0` (`0x10`) |
| 3 | Code user (32 bits, Flat, Ring 3) | `RX` | `(3 << 3) \| 3` (`0x1B`) |
| 4 | Données user (32 bits, Flat, Ring 3) | `RW` | `(4 << 3) \| 3` (`0x23`) |
| 5 | `TSS` (32 bits, Flat, Ring 0) | Système, `type = 0x9` | `(5 << 3) \| 0` (`0x28`) |

## 3. Pagination

| Zone | Adresses physiques | Taille | PGD | Droits |
| :--- | :--- | :--- | :--- | :--- |
| Section noyau | `0x00000000` – `0x003FFFFF` | 4 Mo | Noyau, T1, T2 | `lvl = 0`, `rw = 1` |
| Section utilisateurs | à partir de `0x00400000` | $\ge 4\text{ Ko}$ | T1, T2 | `lvl = 1`, `rw = 1` |
| Pile noyau T1 | à partir de `0x00500000` | 4 Ko | Noyau, T1, T2 | `lvl = 0`, `rw = 1` |
| Pile noyau T2 | à partir de `0x00501000` | 4 Ko | Noyau, T1, T2 | `lvl = 0`, `rw = 1` |
| PGD Noyau | à partir de `0x00600000` | 4 Ko | Noyau, T1, T2 | `lvl = 0`, `rw = 1` |
| PTB Noyau | à partir de `0x00601000` | 4 Ko chacune | Noyau, T1, T2 | `lvl = 0`, `rw = 1` |
| PGD T1 | à partir de `0x00700000` | 4 Ko | Noyau, T1, T2 | `lvl = 0`, `rw = 1` |
| PTB T1 | à partir de `0x00701000` | 4 Ko chacune | Noyau, T1, T2 | `lvl = 0`, `rw = 1` |
| PGD T2 | à partir de `0x00800000` | 4 Ko | Noyau, T1, T2 | `lvl = 0`, `rw = 1` |
| PTB T2 | à partir de `0x00801000` | 4 Ko chacune | Noyau, T1, T2 | `lvl = 0`, `rw = 1` |
| Pile user T1 | à partir de `0x00900000` | 4 Ko | T1 | `lvl = 1`, `rw = 1` |
| Pile user T2 | à partir de `0x00901000` | 4 Ko | T2 | `lvl = 1`, `rw = 1` |
| Page partagée | à partir de `0x00A00000` | 4 Ko | T1, T2 | `lvl = 1`, `rw = 1` |

Adresses virtuelles de la page partagée :

* T1 : `0x00B00000`
* T2 : `0x00B01000`

## 4. Tests

Les modifications liées à l'intégration des tests (`tp_exam/Makefile`, `tp_exam/tp.c`, `tp_exam/user.c`) sont regroupées dans `tp_exam/tests.patch`.

Pour vérifier qu'il s'applique proprement :

```bash
git -C .. apply --check tp_exam/tests.patch
```

### Non destructifs

* `syscall_pointer_guards` : vérifie le rejet des pointeurs invalides / hors périmètre (ex. `NULL`, `0x100000`, `0x600000`, `0xa03000`, `0xdeadbeef`, `0xfffffffc`, `0xa01001`) et le skip de `0xa02000` sous `pgd_krn`.
* `syscall_abi_and_logs` : contrôle l'ABI des syscalls et les logs d'erreur (dont `unknown syscall nr 57005`).
* `gdt_bounds_and_selectors` : lit `GDTR` (base, limite) et les sélecteurs actifs (`CS`, `DS`, `SS`, `TR`).
* `stacks_and_preemption` : vérifie que `ESP` reste stable avant/après et que la préemption tourne bien.

### Sondes destructives (à lancer à part)

* `test_paging_isolation_and_user_span` (`CRASH_TEST_PAGING`) : lecture forcée sur `0x00A02000U` pour tester `#PF` (`int #14`).
* `test_gdt_invalid_selector_crash` (`CRASH_TEST_GDT`) : chargement de `0xFFF8` hors GDT pour tester `#GP` (`int #13`).

### Résultats observés

* Boot & pagination : OK (`Kernel` `0x600000`, `Task 1` `0x700000` remap `0xa01000 -> 0xa00000`, `Task 2` `0x800000` remap `0xa02000 -> 0xa00000`).
* `syscall_pointer_guards` : OK.
* `syscall_abi_and_logs` : OK.
* `gdt_bounds_and_selectors` : OK (`GDTR base=0x308f90 limit=47`, `CS=0x8`, `DS=0x10`, `SS=0x10`, `TR=0x28`).
* `stacks_and_preemption` : OK (`ESP before=0x301fa0 after=0x301fa0`, logs syscalls pendant la boucle).
* Sonde `#GP` : OK (`int #13`, `error 0xfff8`, `index:8191`, `fatal exception !`).
* Sonde `#PF` : `run_all_tests` et `test_paging_isolation_and_user_span` sont bien dans `kernel.elf` (`nm`), par contre sur nos runs QEMU c'est `#GP` qui sort en premier (pas de log `#PF` isolé).

Les garde-fous mémoire, la GDT et les piles tiennent la route. Pour `fatal exception !` à la fin du run `#GP`, c'est normal : la sonde provoque une faute fatale volontaire, donc le handler dump l'état et coupe l'exécution au lieu de continuer.

## 5. Lancement

Toujours faire `make clean` avant de changer les flags pour éviter de garder de vieux `.o`.

Nominal :

```bash
make clean && make
make qemu
```

Suite non destructive :

```bash
make clean && make ENABLE_TESTS=1
make qemu ENABLE_TESTS=1
```

Sonde `#PF` :

```bash
make clean && make ENABLE_TESTS=1 TEST_DEFS="-DENABLE_CRASH_TESTS -DCRASH_TEST_PAGING"
make qemu ENABLE_TESTS=1 TEST_DEFS="-DENABLE_CRASH_TESTS -DCRASH_TEST_PAGING"
```

Sonde `#GP` :

```bash
make clean && make ENABLE_TESTS=1 TEST_DEFS="-DENABLE_CRASH_TESTS -DCRASH_TEST_GDT"
make qemu ENABLE_TESTS=1 TEST_DEFS="-DENABLE_CRASH_TESTS -DCRASH_TEST_GDT"
```
