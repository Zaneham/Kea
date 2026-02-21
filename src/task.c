/* ---- Kea RTOS — Task Scheduler ---- */
/*  Round-robin preemptive scheduler with fixed task pool.     */
/*  No malloc. No priority inversion. No drama.               */

#include "task.h"
#include "uart.h"

/* ---- Task Pool (CSECT) ---- */
TCBLK  TCBPOOL[TCBMAX];        /* DS 16TCBLK — the pool       */
int    TCNT;                    /* DS 1F  — active task count   */
int    CURTSK;                  /* DS 1F  — current task index  */

/* ---- TSKINIT — Initialise Task Subsystem ---- */
void TSKINIT(void)
{
    int i;
    for (i = 0; i < TCBMAX; i++) {
        TCBPOOL[i].TSTATE = TSFREE;
    }
    TCNT   = 0;
    CURTSK = -1;
}

/* ---- TSKCRT — Create Task ---- */
/*  Allocates a TCB from the pool, sets up initial context     */
/*  so that CTXRST will jump to the entry function.           */
/*  Returns task index, or -1 if pool is full.                */
int TSKCRT(void (*entry)(void), uint8_t prio)
{
    int i;
    if (TCNT >= TCBMAX) {
        return -1;              /* pool exhausted              */
    }

    /* Find a free slot (bounded scan) */
    for (i = 0; i < TCBMAX; i++) {
        if (TCBPOOL[i].TSTATE == TSFREE) {
            break;
        }
    }
    if (i >= TCBMAX) {
        return -1;              /* shouldn't happen, but guard */
    }

    TCBLK *t = &TCBPOOL[i];

    /* Zero out context */
    int r;
    for (r = 0; r < 32; r++) {
        t->CTX.SAVREGS[r] = 0;
    }

    /* Set stack pointer (x2/sp) to top of this task's stack   */
    /* Stack grows down, so sp = base + size, aligned to 16    */
    uint64_t stktop = (uint64_t)(uintptr_t)&t->TSKSTK[STKSZ];
    stktop &= ~0xFUL;          /* 16-byte alignment           */
    t->CTX.SAVREGS[2] = stktop;/* x2 = sp                     */

    /* mepc = entry function address                           */
    t->CTX.SAVMEPC = (uint64_t)(uintptr_t)entry;

    /* mstatus: enable machine interrupts (MIE=1, MPIE=1,     */
    /*          MPP=11 for machine mode)                       */
    t->CTX.SAVMST = (3UL << 11) | (1UL << 7) | (1UL << 3);

    t->TSTATE = TSREADY;
    t->TPRIO  = prio;
    TCNT++;

    return i;
}

/* ---- SCHRUN — Round-Robin Scheduler ---- */
/*  Called from timer interrupt. Picks the next TSREADY task.  */
/*  If nobody's ready, stays on current. Life goes on.        */
void SCHRUN(void)
{
    if (TCNT == 0) {
        return;                 /* no tasks, nothing to do     */
    }

    /* Mark current as ready (if it was running) */
    if (CURTSK >= 0 && CURTSK < TCBMAX) {
        if (TCBPOOL[CURTSK].TSTATE == TSRUN) {
            TCBPOOL[CURTSK].TSTATE = TSREADY;
        }
    }

    /* Scan forward for next ready task (bounded) */
    int next = (CURTSK + 1) % TCBMAX;
    int i;
    for (i = 0; i < TCBMAX; i++) {
        if (TCBPOOL[next].TSTATE == TSREADY) {
            TCBPOOL[next].TSTATE = TSRUN;
            CURTSK = next;
            return;
        }
        next = (next + 1) % TCBMAX;
    }

    /* Nobody ready. Keep current if valid. */
    if (CURTSK >= 0 && CURTSK < TCBMAX) {
        TCBPOOL[CURTSK].TSTATE = TSRUN;
    }
}

/* ---- TSKYD — Voluntary Yield ---- */
/*  A task calls this when it's feeling generous.             */
void TSKYD(void)
{
    /* Trigger a software-level reschedule via ecall.          */
    /* For now, just spin until timer preempts us.             */
    __asm__ volatile ("nop");
}
