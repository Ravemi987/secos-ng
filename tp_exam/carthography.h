/**
 * @file carthography.h
 * @brief Définitions des adresses physiques et virtuelles pour la cartographie mémoire du projet. 
 * @date 2026-12-22
 * 
 */

#ifndef __CARTOGRAPHY_H__
#define __CARTOGRAPHY_H__

/* -------------------------------------------------------------------------- */
/* Zones globales                                                          */
/* -------------------------------------------------------------------------- */
#define KERNEL_MEM_START      0x00000000
#define KERNEL_MEM_END        0x003FFFFF

#define USER_MEM_START        0x00400000

/* -------------------------------------------------------------------------- */
/* Piles noyau (4 Ko chacune, lvl = 0)                                     */
/* -------------------------------------------------------------------------- */
#define KSTACK_T1_BASE        0x00500000
#define KSTACK_T1_TOP         (KSTACK_T1_BASE + PAGE_SIZE)  /* 0x00501000 */

#define KSTACK_T2_BASE        0x00501000
#define KSTACK_T2_TOP         (KSTACK_T2_BASE + PAGE_SIZE)  /* 0x00502000 */

/* -------------------------------------------------------------------------- */
/* Tables de pagination (PGD et début des PTB, lvl = 0)                    */
/* -------------------------------------------------------------------------- */
#define PGD_KRN_ADDR          0x00600000
#define PTB_KRN_START         0x00601000

#define PGD_T1_ADDR           0x00700000
#define PTB_T1_START          0x00701000

#define PGD_T2_ADDR           0x00800000
#define PTB_T2_START          0x00801000


/*
On aura besoin d'environ 3 PTB (12 Mo).
Pour rappel, nous avons décidé de la carthographie suivante :  

Section                     Adresses physiques			Taille      	Présent dans quel PGD 			Droits

Section noyau      			0x00000000 à 0x003FFFFF		4 Mo			Noyau, T1, T2					lvl = 0, rw = 1
Section utilisateurs		commence à 0x00400000		>= 4 Ko			T1, T2							lvl = 1, rw = 1

PGD Noyau					commence à 0x00600000		4 Ko			Noyau, T1, T2					lvl = 0, rw = 1
PTB Noyau					commence à 0x00601000		4 Ko chacune	Noyau, T1, T2					lvl = 0, rw = 1

PGD T1						commence à 0x00700000		4 Ko			Noyau, T1, T2					lvl = 0, rw = 1
PTB T1						commence à 0x00701000		4 Ko chacune	Noyau, T1, T2					lvl = 0, rw = 1

PGD T2						commence à 0x00800000		4 Ko		    Noyau, T1, T2					lvl = 0, rw = 1
PTB T2						commence à 0x00801000		4 Ko chacune	Noyau, T1, T2					lvl = 0, rw = 1

Pile noyau T1				commence à 0x00500000		4 Ko			Noyau, T1, T2					lvl = 0, rw = 1
Pile noyau T2				commence à 0x00501000		4 Ko			Noyau, T1, T2					lvl = 0, rw = 1

Pile user T1				commence à 0x00900000		4 Ko			T1								lvl = 1, rw = 1
Pile user T2				commence à 0x00901000		4 Ko			T2								lvl = 1, rw = 1

Page partagée				commence à 0x00A00000		4 Ko			T1, T2							lvl = 1, rw = 1 
Adresse virtuelle T1 : 0x00A01000
Adresse virtuelle T2 : 0x00A02000
*/
#define PTB_NR                3

/* -------------------------------------------------------------------------- */
/* Piles utilisateur (4 Ko chacune, lvl = 1)                               */
/* -------------------------------------------------------------------------- */
#define USTACK_T1_BASE        0x00900000
#define USTACK_T1_TOP         (USTACK_T1_BASE + PAGE_SIZE)  /* 0x00901000 */

#define USTACK_T2_BASE        0x00901000
#define USTACK_T2_TOP         (USTACK_T2_BASE + PAGE_SIZE)  /* 0x00902000 */

/* -------------------------------------------------------------------------- */
/* Mémoire partagée (4 Ko, lvl = 1)                                        */
/* -------------------------------------------------------------------------- */
#define SHARED_PAGE_PHYS      0x00A00000
#define SHARED_PAGE_VADDR_T1  0x00A01000
#define SHARED_PAGE_VADDR_T2  0x00A02000

#endif
