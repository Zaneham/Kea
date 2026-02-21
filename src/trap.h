/* ---- Kea RTOS — Trap Interface ---- */
/*  Exceptions, interrupts, and the occasional existential    */
/*  crisis. All handled here.                                 */

#ifndef KEA_TRAP_H
#define KEA_TRAP_H

#include <stdint.h>

/* ---- Entry Points ---- */
void TRPHND(uint64_t mcause, uint64_t mepc, uint64_t mtval);
void PANICC(const char *msg, uint64_t val);

#endif /* KEA_TRAP_H */
