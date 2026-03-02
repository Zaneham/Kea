/* ---- Kea RTOS — Task Interface ---- */
/*  Fixed-pool preemptive multitasking. No malloc, no mercy.  */

#ifndef KEA_TASK_H
#define KEA_TASK_H

#include <stdint.h>

/* ---- Pool Equates (EQU) ---- */
#define TCBMAX    16            /* max tasks in pool           */
#define STKSZ     4096          /* per-task stack bytes         */

/* ---- Priority Equates (EQU) ---- */
#define PRIOHI 0    /* she's in a rush (highest priority)*/
#define PRIDFLT 128 /*default priority*/
#define PRILOW 255 /*lowest/ idle tier*/

/* ---- Task States (EQU) ---- */
#define TSFREE    0             /* slot unused                 */
#define TSREADY   1             /* ready to run                */
#define TSRUN     2             /* currently executing         */

/* ---- CTXBLK DSECT ---- */
/*  Saved register context. 32 GP regs + mepc + mstatus.      */
typedef struct {
    uint64_t SAVREGS[32];       /* DS 32D  — GP registers x0-x31 */
    uint64_t SAVMEPC;           /* DS 1D   — exception PC      */
    uint64_t SAVMST;            /* DS 1D   — machine status    */
} CTXBLK;

/* ---- TCBLK DSECT ---- */
/*  Maps a task control block. Each task gets one of these     */
/*  from TCBPOOL. If you run out, that's your problem.        */
typedef struct {
    CTXBLK   CTX;               /* saved context               */
    uint8_t  TSKSTK[STKSZ];    /* DS XL4096 — task stack      */
    uint8_t  TSTATE;            /* DS 1X   — current state     */
    uint8_t  TPRIO;             /* DS 1X   — priority (unused) */
} TCBLK;

/* ---- Entry Points ---- */
void TSKINIT(void);                            /* init task subsystem  */
int  TSKCRT(void (*entry)(void), uint8_t prio);/* create task          */
void SCHRUN(void);                             /* pick next task       */
void TSKYD(void);                              /* voluntary yield      */

/* ---- Globals (CSECT) ---- */
extern TCBLK  TCBPOOL[TCBMAX];  /* task pool                   */
extern int    TCNT;             /* active task count            */
extern int    CURTSK;           /* current task index           */

#endif /* KEA_TASK_H */
