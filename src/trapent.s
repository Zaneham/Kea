# ---- Kea RTOS — Trap Entry with Context Switch ----
# Saves context to current TCBLK (if scheduler active),
# calls C handler, restores from (possibly different) TCBLK.
# The beating heart of preemptive multitasking.

    .section .text
    .global  TRPENT
    .global  CTXBOOT
    .extern  TRPHND
    .extern  TCBPOOL
    .extern  CURTSK
    .balign  4

# ---- CTXBLK field offsets (DS mapping) ----
# SAVREGS: 32 * 8 = 256 bytes at offset 0
# SAVMEPC: 8 bytes at offset 256
# SAVMST:  8 bytes at offset 264
.equ CTX_REGS,  0
.equ CTX_MEPC,  256
.equ CTX_MST,   264
.equ CTX_SIZE,  272

# ---- TCBLK size (DSECT length) ----
# CTX(272) + TSKSTK(4096) + TSTATE(1) + TPRIO(1) + padding
# sizeof(CTXBLK)=272, sizeof(TSKSTK)=4096, +2 = 4370
# Aligned: let the linker handle it. Use actual sizeof.
.equ TCBLK_SZ,  4376           # 272 + 4096 + 8 (padded to 8)

TRPENT:
    # ---- Check if Scheduler is Active ----
    # If CURTSK < 0, we're in boot mode — use stack frame.
    csrrw   tp, mscratch, tp    # swap tp with mscratch
    beqz    tp, .Lboot_trap     # if mscratch was 0, boot mode

    # ---- Save Context to Current TCBLK ----
    # tp points to current TCBLK's CTXBLK
    sd      x1,   (1*8)(tp)    # ra
    sd      x3,   (3*8)(tp)    # gp
    # x4/tp saved via mscratch later
    sd      x5,   (5*8)(tp)    # t0
    sd      x6,   (6*8)(tp)    # t1
    sd      x7,   (7*8)(tp)    # t2
    sd      x8,   (8*8)(tp)    # s0
    sd      x9,   (9*8)(tp)    # s1
    sd      x10, (10*8)(tp)    # a0
    sd      x11, (11*8)(tp)    # a1
    sd      x12, (12*8)(tp)    # a2
    sd      x13, (13*8)(tp)    # a3
    sd      x14, (14*8)(tp)    # a4
    sd      x15, (15*8)(tp)    # a5
    sd      x16, (16*8)(tp)    # a6
    sd      x17, (17*8)(tp)    # a7
    sd      x18, (18*8)(tp)    # s2
    sd      x19, (19*8)(tp)    # s3
    sd      x20, (20*8)(tp)    # s4
    sd      x21, (21*8)(tp)    # s5
    sd      x22, (22*8)(tp)    # s6
    sd      x23, (23*8)(tp)    # s7
    sd      x24, (24*8)(tp)    # s8
    sd      x25, (25*8)(tp)    # s9
    sd      x26, (26*8)(tp)    # s10
    sd      x27, (27*8)(tp)    # s11
    sd      x28, (28*8)(tp)    # t3
    sd      x29, (29*8)(tp)    # t4
    sd      x30, (30*8)(tp)    # t5
    sd      x31, (31*8)(tp)    # t6

    # Save sp (x2)
    sd      sp,   (2*8)(tp)

    # Save the original tp (x4) from mscratch
    csrr    t0, mscratch
    sd      t0,   (4*8)(tp)

    # Save mepc and mstatus
    csrr    t0, mepc
    sd      t0, CTX_MEPC(tp)
    csrr    t0, mstatus
    sd      t0, CTX_MST(tp)

    # ---- Use kernel stack for C handler ----
    la      sp, __stack_top

    # ---- Call C Handler ----
    csrr    a0, mcause
    csrr    a1, mepc
    csrr    a2, mtval
    call    TRPHND

    # ---- Restore Context from (possibly new) CURTSK ----
    # Load CURTSK index, compute TCBLK pointer
    la      t0, CURTSK
    lw      t1, 0(t0)
    # tp = &TCBPOOL[CURTSK].CTX
    la      t0, TCBPOOL
    li      t2, TCBLK_SZ
    mul     t2, t1, t2
    add     tp, t0, t2

    # Restore mepc and mstatus
    ld      t0, CTX_MEPC(tp)
    csrw    mepc, t0
    ld      t0, CTX_MST(tp)
    csrw    mstatus, t0

    # Set mscratch to point to this TCBLK for next trap
    csrw    mscratch, tp

    # Restore GP registers
    ld      x1,   (1*8)(tp)
    ld      x3,   (3*8)(tp)
    # x4/tp restored last
    ld      x5,   (5*8)(tp)
    ld      x6,   (6*8)(tp)
    ld      x7,   (7*8)(tp)
    ld      x8,   (8*8)(tp)
    ld      x9,   (9*8)(tp)
    ld      x10, (10*8)(tp)
    ld      x11, (11*8)(tp)
    ld      x12, (12*8)(tp)
    ld      x13, (13*8)(tp)
    ld      x14, (14*8)(tp)
    ld      x15, (15*8)(tp)
    ld      x16, (16*8)(tp)
    ld      x17, (17*8)(tp)
    ld      x18, (18*8)(tp)
    ld      x19, (19*8)(tp)
    ld      x20, (20*8)(tp)
    ld      x21, (21*8)(tp)
    ld      x22, (22*8)(tp)
    ld      x23, (23*8)(tp)
    ld      x24, (24*8)(tp)
    ld      x25, (25*8)(tp)
    ld      x26, (26*8)(tp)
    ld      x27, (27*8)(tp)
    ld      x28, (28*8)(tp)
    ld      x29, (29*8)(tp)
    ld      x30, (30*8)(tp)
    ld      x31, (31*8)(tp)

    # Restore sp
    ld      sp,   (2*8)(tp)

    # Restore tp last
    ld      tp,   (4*8)(tp)

    mret

# ---- Boot Mode Trap (no scheduler) ----
# Simple stack-frame save/restore for traps before TSKINIT.
.Lboot_trap:
    csrrw   tp, mscratch, tp    # restore tp (mscratch was 0)
    addi    sp, sp, -256
    sd      ra,   0(sp)
    sd      t0,   8(sp)
    sd      t1,  16(sp)
    sd      t2,  24(sp)
    sd      a0,  48(sp)
    sd      a1,  56(sp)
    sd      a2,  64(sp)
    sd      a3,  72(sp)
    sd      a4,  80(sp)
    sd      a5,  88(sp)
    sd      a6,  96(sp)
    sd      a7, 104(sp)
    sd      t3, 192(sp)
    sd      t4, 200(sp)
    sd      t5, 208(sp)
    sd      t6, 216(sp)

    csrr    a0, mcause
    csrr    a1, mepc
    csrr    a2, mtval
    call    TRPHND

    ld      ra,   0(sp)
    ld      t0,   8(sp)
    ld      t1,  16(sp)
    ld      t2,  24(sp)
    ld      a0,  48(sp)
    ld      a1,  56(sp)
    ld      a2,  64(sp)
    ld      a3,  72(sp)
    ld      a4,  80(sp)
    ld      a5,  88(sp)
    ld      a6,  96(sp)
    ld      a7, 104(sp)
    ld      t3, 192(sp)
    ld      t4, 200(sp)
    ld      t5, 208(sp)
    ld      t6, 216(sp)
    addi    sp, sp, 256
    mret

# ---- CTXBOOT — Start First Task ----
# Called from C to jump into the first scheduled task.
# Loads context from TCBPOOL[CURTSK] and mrets into it.
CTXBOOT:
    la      t0, CURTSK
    lw      t1, 0(t0)
    la      t0, TCBPOOL
    li      t2, TCBLK_SZ
    mul     t2, t1, t2
    add     tp, t0, t2

    # Set mscratch for future traps
    csrw    mscratch, tp

    # Load mepc and mstatus
    ld      t0, CTX_MEPC(tp)
    csrw    mepc, t0
    ld      t0, CTX_MST(tp)
    csrw    mstatus, t0

    # Load all GP regs
    ld      x1,   (1*8)(tp)
    ld      x3,   (3*8)(tp)
    ld      x5,   (5*8)(tp)
    ld      x6,   (6*8)(tp)
    ld      x7,   (7*8)(tp)
    ld      x8,   (8*8)(tp)
    ld      x9,   (9*8)(tp)
    ld      x10, (10*8)(tp)
    ld      x11, (11*8)(tp)
    ld      x12, (12*8)(tp)
    ld      x13, (13*8)(tp)
    ld      x14, (14*8)(tp)
    ld      x15, (15*8)(tp)
    ld      x16, (16*8)(tp)
    ld      x17, (17*8)(tp)
    ld      x18, (18*8)(tp)
    ld      x19, (19*8)(tp)
    ld      x20, (20*8)(tp)
    ld      x21, (21*8)(tp)
    ld      x22, (22*8)(tp)
    ld      x23, (23*8)(tp)
    ld      x24, (24*8)(tp)
    ld      x25, (25*8)(tp)
    ld      x26, (26*8)(tp)
    ld      x27, (27*8)(tp)
    ld      x28, (28*8)(tp)
    ld      x29, (29*8)(tp)
    ld      x30, (30*8)(tp)
    ld      x31, (31*8)(tp)
    ld      sp,   (2*8)(tp)
    ld      tp,   (4*8)(tp)

    mret
