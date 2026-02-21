/* ---- Kea RTOS — UART Driver ---- */
/*  Writes bytes to the ns16550a. No flow control, no FIFO,   */
/*  no nonsense. If QEMU can't keep up, that's QEMU's problem.*/

#include "uart.h"

/* ---- MMIO Access ---- */
#define UARTREG(off)  (*(volatile uint8_t *)(UARTBA + (off)))

/* ---- UARTPT — Put Character ---- */
void UARTPT(char c)
{
    UARTREG(0) = (uint8_t)c;
}

/* ---- UARTPS — Put String ---- */
void UARTPS(const char *s)
{
    /* Bounded by null terminator. If your string isn't       */
    /* terminated, you deserve what happens next.             */
    while (*s != '\0') {
        UARTPT(*s);
        s++;
    }
}

/* ---- UARTHX — Put Hex ---- */
/*  Prints a 64-bit value as 16 hex digits. No prefix.        */
void UARTHX(uint64_t v)
{
    static const char HEX[] = "0123456789abcdef";
    int i;
    for (i = 60; i >= 0; i -= 4) {
        UARTPT(HEX[(v >> i) & 0xFU]);
    }
}
