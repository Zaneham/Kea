/* ---- Kea RTOS — Kernel Entry ---- */
/*  The smallest RTOS in New Zealand. Possibly the world.     */
/*  Named after the alpine parrot that tears apart anything   */
/*  poorly built.                         */

#include "uart.h"
#include "timer.h"
#include "task.h"
#include "sync.h"

/* ---- CTXBOOT — defined in trapent.s ---- */
extern void CTXBOOT(void);

/* ---- Shared State (CSECT) ---- */
static SPNLCK  CNTLCK;         /* DS 1SPNLCK — counter guard  */
static volatile uint32_t SHRCNT;/* DS 1F  — shared counter     */
#define ITRMAX  10000U          /* iterations per task          */

/* ---- Demo Task A ---- */
/*  Increments shared counter under spinlock.                 */
static void TASKA(void)
{
    uint32_t i;
    for (i = 0; i < ITRMAX; i++) {
        SPNACQ(&CNTLCK);
        SHRCNT++;
        SPNREL(&CNTLCK);
    }
    UARTPS("[A] done, count=");
    UARTHX((uint64_t)SHRCNT);
    UARTPS("\n");

    /* Task complete — spin forever */
    for (;;) {
        __asm__ volatile ("wfi");
    }
}

/* ---- Demo Task B ---- */
/*  Also increments shared counter under spinlock.            */
static void TASKB(void)
{
    uint32_t i;
    for (i = 0; i < ITRMAX; i++) {
        SPNACQ(&CNTLCK);
        SHRCNT++;
        SPNREL(&CNTLCK);
    }
    UARTPS("[B] done, count=");
    UARTHX((uint64_t)SHRCNT);
    UARTPS("\n");

    /* Task complete — spin forever */
    for (;;) {
        __asm__ volatile ("wfi");
    }
}

/* ---- main — Kernel Entry Point ---- */
int main(void)
{
    UARTPS("Kea RTOS v0.1\n");
    UARTPS("  target:  rv64imac\n");
    UARTPS("  machine: qemu-virt\n");
    UARTPS("  malloc:  no\n");
    UARTPS("  bloat:   also no\n");

    /* Init subsystems */
    TSKINIT();
    SPNINIT(&CNTLCK);
    SHRCNT = 0;

    /* Create demo tasks — different priorities to exercise scheduler */
    TSKCRT(TASKA, PRIOHI);
    TSKCRT(TASKB, PRIDFLT);
    UARTPS("  tasks:   2 created (A=PRIOHI, B=PRIDFLT)\n");

    /* Arm timer for preemption */
    TMRINIT();
    UARTPS("  timer:   armed\n");

    UARTPS("  test:    spinlock counter (2 x ");
    UARTHX((uint64_t)ITRMAX);
    UARTPS(" = ");
    UARTHX((uint64_t)(ITRMAX * 2U));
    UARTPS(" expected)\n");
    UARTPS("  sched:   go\n\n");

    /* Start first task — this never returns */
    SCHRUN();
    CTXBOOT();

    /* Should never reach here */
    for (;;) {
        __asm__ volatile ("wfi");
    }

    return 0;
}
