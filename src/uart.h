/* ---- Kea RTOS — UART Interface ---- */
/*  ns16550a at 0x10000000 on QEMU virt.                      */
/*  No init needed — QEMU is polite like that.                */

#ifndef KEA_UART_H
#define KEA_UART_H

#include <stdint.h>

/* ---- Address Equates (EQU) ---- */
#define UARTBA  0x10000000UL    /* UART base address          */

/* ---- Entry Points ---- */
void UARTPT(char c);                   /* put char            */
void UARTPS(const char *s);            /* put string          */
void UARTHX(uint64_t v);               /* put hex (16 digits) */

#endif /* KEA_UART_H */
