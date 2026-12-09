/*
 * FreeRTOS port for Power Architecture e200, VLE.
 * External interrupt entry (IVOR4, INTC in software vector mode) and
 * context restore. The INTC addresses come from the chip header on the
 * assembler include path.
 *
 * Handlers run with interrupts disabled, on the start-up stack.
 *
 * Context saved on the task's stack (offsets from r1, 0xA0 bytes):
 *   0x00  back chain
 *   0x04  LR save word for the functions called from here
 *   0x08  SRR0, SRR1
 *   0x10  CR, LR, CTR, XER
 *   0x20  r0, r3..r12
 *   0x4C  r14..r31
 *   0x94  SPEFSCR, only when configE200_SAVE_SPEFSCR is 1
 * r2 and r13 are the small data bases, the same for every task. port.c
 * (pxPortInitialiseStack) builds the same layout.
 */

#include "freertos_e200_chip.h"
#include "FreeRTOSConfig.h"

#ifndef configE200_SAVE_SPEFSCR
    #define configE200_SAVE_SPEFSCR 0
#endif

    .globl  IVOR4_Handler
    .globl  vPortRestoreContext
    .extern pxCurrentTCB
    .extern ulPortYieldRequired
    .extern ulPortInterruptNesting
    .extern vTaskSwitchContext
    .extern __SP_INIT

    .equ  INTC_IACKR, portINTC_IACKR_ADDRESS
    .equ  INTC_EOIR,  portINTC_EOIR_ADDRESS
    .equ  CTX_SIZE,   0xA0

    .section .text.IVOR4_Handler, "axv"
    .align 4

IVOR4_Handler:
    /* Save the context of the interrupted task on its stack */
    e_add16i    %r1, %r1, -CTX_SIZE     /* e_stwu reaches 128 bytes only */
    e_stmvgprw  0x20 (%r1)              /* r0, r3..r12 */
    e_add16i    %r3, %r1, CTX_SIZE
    se_stw      %r3, 0 (%r1)            /* back chain */
    e_stmvsrrw  0x08 (%r1)              /* SRR0, SRR1 */
    e_stmvsprw  0x10 (%r1)              /* CR, LR, CTR, XER */
    e_stmw      %r14, 0x4C (%r1)        /* r14..r31 */
#if ( configE200_SAVE_SPEFSCR == 1 )
    mfspr       %r3, 512                /* SPEFSCR, after r3 is already saved */
    e_stw       %r3, 0x94 (%r1)         /* se_stw reaches 0x3C only */
#endif

    /* pxCurrentTCB->pxTopOfStack = r1 */
    e_lis       %r3, pxCurrentTCB@h
    e_or2i      %r3, pxCurrentTCB@l
    se_lwz      %r3, 0 (%r3)
    se_stw      %r1, 0 (%r3)

    /* Run the handler on the start-up stack, which main() no longer uses */
    e_lis       %r1, __SP_INIT@h
    e_or2i      %r1, __SP_INIT@l
    e_add16i    %r1, %r1, -16
    se_li       %r3, 0
    se_stw      %r3, 0 (%r1)            /* null back chain */

    /* Handlers must not call a task critical section. */
    e_lis       %r3, ulPortInterruptNesting@h
    e_or2i      %r3, ulPortInterruptNesting@l
    se_lwz      %r4, 0 (%r3)
    e_add16i    %r4, %r4, 1
    se_stw      %r4, 0 (%r3)

    /* Reading IACKR acknowledges the interrupt and gives the address of its
       entry in the vector table */
    e_lis       %r3, INTC_IACKR@ha
    e_lwz       %r3, INTC_IACKR@l (%r3)
    se_lwz      %r3, 0 (%r3)
    se_mtlr     %r3
    se_blrl                             /* call the C handler */

    /* End of interrupt */
    mbar                                /* flag clearing done before EOIR */
    se_li       %r4, 0
    e_lis       %r3, INTC_EOIR@ha
    e_stw       %r4, INTC_EOIR@l (%r3)

    e_lis       %r3, ulPortInterruptNesting@h
    e_or2i      %r3, ulPortInterruptNesting@l
    se_lwz      %r4, 0 (%r3)
    e_add16i    %r4, %r4, -1
    se_stw      %r4, 0 (%r3)

    /* Switch to another task if the handler asked for it */
    e_lis       %r3, ulPortYieldRequired@h
    e_or2i      %r3, ulPortYieldRequired@l
    se_lwz      %r4, 0 (%r3)
    se_cmpi     %r4, 0
    se_beq      vPortRestoreContext
    se_li       %r4, 0
    se_stw      %r4, 0 (%r3)
    e_bl        vTaskSwitchContext

    /* Load the context of pxCurrentTCB and return into that task.
       xPortStartScheduler branches here to start the first task. */
vPortRestoreContext:
    e_lis       %r3, pxCurrentTCB@h
    e_or2i      %r3, pxCurrentTCB@l
    se_lwz      %r3, 0 (%r3)
    se_lwz      %r1, 0 (%r3)            /* r1 = pxCurrentTCB->pxTopOfStack */
#if ( configE200_SAVE_SPEFSCR == 1 )
    e_lwz       %r3, 0x94 (%r1)
    mtspr       512, %r3                /* before e_lmvgprw reloads r3 */
#endif
    e_lmw       %r14, 0x4C (%r1)
    e_lmvgprw   0x20 (%r1)
    e_lmvsprw   0x10 (%r1)
    e_lmvsrrw   0x08 (%r1)
    e_add16i    %r1, %r1, CTX_SIZE
    se_rfi
