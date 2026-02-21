/* ---- Kea RTOS — Synchronisation Interface ---- */
/*  Spinlocks and semaphores. Because shared state without    */
/*  locks is just a race condition with extra steps.          */

#ifndef KEA_SYNC_H
#define KEA_SYNC_H

#include <stdint.h>

/* ---- Semaphore Equates (EQU) ---- */
#define SEMQMAX   8             /* max waiters per semaphore   */

/* ---- SPNLCK DSECT ---- */
/*  Spinlock. 0 = free, 1 = held. That's it.                 */
typedef struct {
    volatile uint32_t LOCKED;   /* DS 1F  — lock word          */
} SPNLCK;

/* ---- SEMBLK DSECT ---- */
/*  Counting semaphore with bounded wait queue.               */
typedef struct {
    volatile int32_t  SEMCNT;   /* DS 1F  — count              */
    SPNLCK            SEMSPN;   /* DS 1SPNLCK — guard lock     */
} SEMBLK;

/* ---- Spinlock Entry Points ---- */
void SPNINIT(SPNLCK *lk);              /* initialise          */
void SPNACQ(SPNLCK *lk);               /* acquire (spin)      */
void SPNREL(SPNLCK *lk);               /* release             */

/* ---- Semaphore Entry Points ---- */
void SEMINIT(SEMBLK *sem, int32_t cnt); /* init with count     */
void SEMWAT(SEMBLK *sem);               /* wait (decrement)    */
void SEMSIG(SEMBLK *sem);               /* signal (increment)  */

#endif /* KEA_SYNC_H */
