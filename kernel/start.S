.section .text
.global _start
.extern kernel_main

.set MAIR_VAL, 0xFF
.set TCR_VAL, (16 << 0) | (16 << 16) | (0 << 14) | (0 << 30)

.set SCTLR_M, (1 << 0)
.set SCTLR_C, (1 << 2)
.set SCTLR_I, (1 << 12)

_start:
    ldr x0, =_stack_top
    mov sp, x0

    bl mmu_init

    ldr x0, =MAIR_VAL
    msr mair_el1, x0

    ldr x0, =TCR_VAL
    msr tcr_el1, x0

    ldr x0, =_mmu_l0_table
    msr ttbr0_el1, x0

    mrs x0, sctlr_el1
    orr x0, x0, #SCTLR_M
    orr x0, x0, #SCTLR_C
    orr x0, x0, #SCTLR_I
    msr sctlr_el1, x0

    isb
    dsb sy

    bl kernel_main

halt:
    wfe
    b halt

mmu_init:
    ldr x0, =_mmu_l0_table
    mov x2, #512
1:
    str xzr, [x0], #8
    subs x2, x2, #1
    b.ne 1b

    ldr x0, =_mmu_l1_table
    mov x2, #512
2:
    str xzr, [x0], #8
    subs x2, x2, #1
    b.ne 2b

    ldr x0, =_mmu_l0_table
    ldr x1, =_mmu_l1_table
    orr x1, x1, #0x3
    str x1, [x0]

    ldr x0, =_mmu_l1_table
    mov x1, #0x00000000
    mov x2, #0x401
    orr x1, x1, x2
    str x1, [x0]

    ldr x0, =_mmu_l1_table
    add x0, x0, #8
    mov x1, #0x40000000
    mov x2, #0x401
    orr x1, x1, x2
    str x1, [x0]

    ret

.section .bss
.align 12

.global _mmu_l0_table
.global _mmu_l1_table

_mmu_l0_table:
    .skip 4096

_mmu_l1_table:
    .skip 4096

_stack:
    .skip 4096

_stack_top: