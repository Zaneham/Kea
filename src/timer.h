/* ---- Kea RTOS — Timer Interface ---- */
/*  CLINT timer on QEMU virt. Programs mtimecmp to fire       */
/*  periodic interrupts. The heartbeat of the scheduler.      */

#ifndef KEA_TIMER_H
#define KEA_TIMER_H

#include <stdint.h>

/* ---- Address Equates (EQU) ---- */
#define CLINTBA   0x02000000UL  /* CLINT base address         */
#define MTIMEAD   (CLINTBA + 0xBFF8UL)  /* mtime register     */
#define MTCMPAD   (CLINTBA + 0x4000UL)  /* mtimecmp hart 0    */

/* ---- Timing Equates (EQU) ---- */
#define TMRIVAL   1000000UL     /* timer interval (ticks)      */

/* ---- Entry Points ---- */
void    TMRINIT(void);          /* arm first timer interrupt   */
void    TMRHND(void);           /* handle timer interrupt      */
uint64_t TMRREAD(void);         /* read current mtime          */

#endif /* KEA_TIMER_H */
