/* ---- Kea RTOS — Trap Handler ---- */
/*  Dispatches interrupts and exceptions from TRPENT.          */
/*  If we don't know what it is, we panic. Simple.            */

#include "trap.h"
#include "uart.h"
#include "timer.h"

/* ---- mcause Bit Layout (EQU) ---- */
#define MCINTBT  (1UL << 63)    /* interrupt bit (MSB)        */
#define MCTIMER  7UL            /* machine timer interrupt     */

/* ---- PANICC — Kernel Panic ---- */
/*  Prints a message and halts. The RTOS equivalent of        */
/*  throwing your hands up and walking away.                  */
void PANICC(const char *msg, uint64_t val)
{
    UARTPS("\n!!! PANIC: ");
    UARTPS(msg);
    UARTPS(" [0x");
    UARTHX(val);
    UARTPS("]\n");

    /* Halt forever. Interrupts off, lights out. */
    for (;;) {
        __asm__ volatile ("wfi");
    }
}

/* ---- TRPHND — Trap Dispatcher ---- */
void TRPHND(uint64_t mcause, uint64_t mepc, uint64_t mtval)
{
    if (mcause & MCINTBT) {
        /* ---- Interrupt ---- */
        uint64_t code = mcause & ~MCINTBT;
        if (code == MCTIMER) {
            TMRHND();
            (void)mepc;
            (void)mtval;
            return;
        }
        PANICC("unhandled interrupt, mcause", mcause);
    } else {
        /* ---- Exception ---- */
        UARTPS("\n!!! EXCEPTION\n");
        UARTPS("  mcause: 0x"); UARTHX(mcause); UARTPS("\n");
        UARTPS("  mepc:   0x"); UARTHX(mepc);   UARTPS("\n");
        UARTPS("  mtval:  0x"); UARTHX(mtval);  UARTPS("\n");
        PANICC("fatal exception", mcause);
    }
}
