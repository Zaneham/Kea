/* ---- Kea RTOS — Timer Driver ---- */
/*  Programs the CLINT to fire periodic machine timer          */
/*  interrupts. Without this, preemption is just a theory.    */

#include "timer.h"
#include "uart.h"
#include "task.h"

/* ---- MMIO Access ---- */
#define MTIME     (*(volatile uint64_t *)MTIMEAD)
#define MTIMECMP  (*(volatile uint64_t *)MTCMPAD)

/* ---- Tick Counter (CSECT) ---- */
static uint64_t TICKCNT;        /* DS 1D  — ticks since boot  */

/* ---- TMRINIT — Arm First Interrupt ---- */
void TMRINIT(void)
{
    TICKCNT = 0;
    MTIMECMP = MTIME + TMRIVAL;

    /* Enable machine timer interrupt: mie |= MTIE (bit 7) */
    __asm__ volatile ("csrs mie, %0" : : "r"(1UL << 7));

    /* Enable global machine interrupts: mstatus |= MIE (bit 3) */
    __asm__ volatile ("csrs mstatus, %0" : : "r"(1UL << 3));
}

/* ---- TMRHND — Timer Interrupt Handler ---- */
/*  Called from TRPHND when mcause == 0x80000007.              */
/*  Rearms the timer and increments the tick counter.         */
void TMRHND(void)
{
    TICKCNT++;
    MTIMECMP = MTIME + TMRIVAL;

    /* Reschedule — pick the next task */
    SCHRUN();
}

/* ---- TMRREAD — Read Current Time ---- */
uint64_t TMRREAD(void)
{
    return MTIME;
}
