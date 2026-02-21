# ---- Kea RTOS — Boot Entry ----
# Sets up stack, clears BSS, jumps to C.
# The hardware equivalent of clearing your throat.

    .section .text.entry
    .global  _start
    .extern  main
    .extern  TRPENT
    .extern  __bss_start
    .extern  __bss_end
    .extern  __stack_top

_start:
    # ---- Stack Setup ----
    la      sp, __stack_top

    # ---- BSS Clear ----
    # Zero the uninitialised data. Bounded by section size.
    la      t0, __bss_start
    la      t1, __bss_end
.Lbss:
    bgeu    t0, t1, .Lbss_done
    sd      zero, 0(t0)
    addi    t0, t0, 8
    j       .Lbss
.Lbss_done:

    # ---- Trap Vector ----
    la      t0, TRPENT
    csrw    mtvec, t0

    # ---- Jump to C ----
    call    main

    # ---- If main returns, spin forever ----
    # An RTOS that returns is just a program with delusions.
.Lhalt:
    wfi
    j       .Lhalt
