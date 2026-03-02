/* ---- Kea RTOS — Task Scheduler ---- */
/*  Priority-based preemptive scheduler with fixed task pool.  */
/*  Lowest TPRIO wins. Equal priority gets round-robin.        */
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

/* ---- SCHRUN — Priority Scheduler ---- */
/*  Lowest TPRIO wins. If you're not the most urgent task,     */
/*  sit down and wait your turn. Equal priority gets           */
/*  round-robin so nobody throws a tantrum.                    */
void SCHRUN(void)
{
    int i;
    int best    = -1;
    uint16_t bestpr = (uint16_t)(PRILOW + 1U); /* worse than any real prio */

    /* No tasks? Go home. */
    if (TCNT == 0) {
        return;
    }

    /* Back of the line, mate */
    if (CURTSK >= 0 && CURTSK < TCBMAX) {
        if (TCBPOOL[CURTSK].TSTATE == TSRUN) {
            TCBPOOL[CURTSK].TSTATE = TSREADY;
        }
    }

    /* Who's the most important person in the room? (bounded) */
    for (i = 0; i < TCBMAX; i++) {
        uint8_t pr;
        if (TCBPOOL[i].TSTATE != TSREADY) {
            continue;
        }
        pr = TCBPOOL[i].TPRIO;

        if ((uint16_t)pr < bestpr) {
            /* You outrank everyone. Congratulations. */
            best   = i;
            bestpr = (uint16_t)pr;
        } else if ((uint16_t)pr == bestpr) {
            /* Same rank — take turns like adults.             */
            /* Whoever's next after CURTSK wins the tiebreak.  */
            int dist_new  = (i    - CURTSK - 1 + TCBMAX) % TCBMAX;
            int dist_best = (best - CURTSK - 1 + TCBMAX) % TCBMAX;
            if (dist_new < dist_best) {
                best = i;
            }
        }
    }

    /* Crown the winner. If nobody showed up, keep the old king. */
    if (best >= 0) {
        TCBPOOL[best].TSTATE = TSRUN;
        CURTSK = best;
    } else if (CURTSK >= 0 && CURTSK < TCBMAX) {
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
