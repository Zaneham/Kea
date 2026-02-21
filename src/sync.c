/* ---- Kea RTOS — Synchronisation Primitives ---- */
/*  Spinlocks via RISC-V A extension (amoswap).               */
/*  Semaphores via spinlock-guarded counter.                  */
/*  If you need more than this, you're building the wrong OS. */

#include "sync.h"

/* ---- SPNINIT — Initialise Spinlock ---- */
void SPNINIT(SPNLCK *lk)
{
    lk->LOCKED = 0;
}

/* ---- SPNACQ — Acquire Spinlock ---- */
/*  Spins until the lock is free, then atomically grabs it.   */
/*  Uses amoswap.w.aq: swap 1 into LOCKED, get old value.    */
/*  If old was 0, we got it. If 1, someone else has it.       */
void SPNACQ(SPNLCK *lk)
{
    uint32_t old;
    for (;;) {
        __asm__ volatile (
            "amoswap.w.aq %0, %1, (%2)"
            : "=r"(old)
            : "r"((uint32_t)1), "r"(&lk->LOCKED)
            : "memory"
        );
        if (old == 0U) {
            break;              /* got the lock                */
        }
        /* Spin. No yield — this is a spinlock, not a therapy session. */
    }
}

/* ---- SPNREL — Release Spinlock ---- */
/*  Uses amoswap.w.rl to store 0 with release semantics.     */
void SPNREL(SPNLCK *lk)
{
    __asm__ volatile (
        "amoswap.w.rl zero, zero, (%0)"
        :
        : "r"(&lk->LOCKED)
        : "memory"
    );
}

/* ---- SEMINIT — Initialise Semaphore ---- */
void SEMINIT(SEMBLK *sem, int32_t cnt)
{
    sem->SEMCNT = cnt;
    SPNINIT(&sem->SEMSPN);
}

/* ---- SEMWAT — Wait (Decrement) ---- */
/*  Spins until count > 0, then decrements. Simple, brutal.  */
void SEMWAT(SEMBLK *sem)
{
    for (;;) {
        SPNACQ(&sem->SEMSPN);
        if (sem->SEMCNT > 0) {
            sem->SEMCNT--;
            SPNREL(&sem->SEMSPN);
            return;
        }
        SPNREL(&sem->SEMSPN);
        /* Spin. Eventually the signal will come. Probably. */
    }
}

/* ---- SEMSIG — Signal (Increment) ---- */
void SEMSIG(SEMBLK *sem)
{
    SPNACQ(&sem->SEMSPN);
    sem->SEMCNT++;
    SPNREL(&sem->SEMSPN);
}
