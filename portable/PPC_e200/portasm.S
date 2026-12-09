/*
 * FreeRTOS port for Power Architecture e200.
 * External interrupt entry (IVOR4, INTC in software vector mode) and
 * context restore. The INTC addresses come from the chip header on the
 * assembler include path. The frame comes from portframe.h.
 *
 * __VLE__ selects VLE or Book E mnemonics of the same sequence.
 * portE200_SAVE_SPE_UPPER selects the SPE doubleword frame. Generic
 * e200z4 and e200z7 both take that frame. e200z4251n3 does not.
 *
 * Handlers run with interrupts disabled, on the start-up stack.
 * r2 and r13 are the small data bases and are not saved.
 */

#include "freertos_e200_chip.h"
#include "FreeRTOSConfig.h"
#include "portframe.h"

    .globl  IVOR4_Handler
    .globl  vPortRestoreContext
    .extern pxCurrentTCB
    .extern ulPortYieldRequired
    .extern ulPortInterruptNesting
    .extern vTaskSwitchContext
    .extern __SP_INIT

    .equ  INTC_IACKR, portINTC_IACKR_ADDRESS
    .equ  INTC_EOIR,  portINTC_EOIR_ADDRESS

#ifdef __VLE__
    .macro port_add dst, src, imm
    e_add16i \dst, \src, \imm
    .endm
    .macro port_stw src, off, base
    e_stw \src, \off(\base)
    .endm
    .macro port_lwz dst, off, base
    e_lwz \dst, \off(\base)
    .endm
    .macro port_li dst, imm
    se_li \dst, \imm
    .endm
    .macro port_la dst, sym
    e_lis \dst, \sym@h
    e_or2i \dst, \sym@l
    .endm
    .macro port_lis_ha dst, sym
    e_lis \dst, \sym@ha
    .endm
    .macro port_lwz_sym dst, sym, base
    e_lwz \dst, \sym@l(\base)
    .endm
    .macro port_stw_sym src, sym, base
    e_stw \src, \sym@l(\base)
    .endm
    .macro port_mtlr reg
    se_mtlr \reg
    .endm
    .macro port_blrl
    se_blrl
    .endm
    .macro port_cmp0 reg
    se_cmpi \reg, 0
    .endm
    .macro port_beq dest
    se_beq \dest
    .endm
    .macro port_rfi
    se_rfi
    .endm
    .macro port_bl dest
    e_bl \dest
    .endm
    .macro port_stmw
    e_stmw %r14, 0x4C(%r1)
    .endm
    .macro port_lmw
    e_lmw %r14, 0x4C(%r1)
    .endm
    .section .text.IVOR4_Handler, "axv"
#else
    .macro port_add dst, src, imm
    addi \dst, \src, \imm
    .endm
    .macro port_stw src, off, base
    stw \src, \off(\base)
    .endm
    .macro port_lwz dst, off, base
    lwz \dst, \off(\base)
    .endm
    .macro port_li dst, imm
    li \dst, \imm
    .endm
    .macro port_la dst, sym
    lis \dst, \sym@h
    ori \dst, \dst, \sym@l
    .endm
    .macro port_lis_ha dst, sym
    lis \dst, \sym@ha
    .endm
    .macro port_lwz_sym dst, sym, base
    lwz \dst, \sym@l(\base)
    .endm
    .macro port_stw_sym src, sym, base
    stw \src, \sym@l(\base)
    .endm
    .macro port_mtlr reg
    mtlr \reg
    .endm
    .macro port_blrl
    blrl
    .endm
    .macro port_cmp0 reg
    cmpwi \reg, 0
    .endm
    .macro port_beq dest
    beq \dest
    .endm
    .macro port_rfi
    rfi
    .endm
    .macro port_bl dest
    bl \dest
    .endm
    .macro port_stmw
    stmw %r14, 0x4C(%r1)
    .endm
    .macro port_lmw
    lmw %r14, 0x4C(%r1)
    .endm
    .section .text.IVOR4_Handler, "ax"
#endif

    .align 4

IVOR4_Handler:
    port_add    %r1, %r1, -portCTX_BYTES

#if ( portE200_SAVE_SPE_UPPER == 1 )
    /* r3's doubleword has to be stored before r3 becomes the base. */
    evstdd      %r3, portCTX_R3_BYTE(%r1)
    port_add    %r3, %r1, portCTX_SPE_BASE
    evstdd      %r0, 0(%r3)
    evstdd      %r4, 8(%r3)
    evstdd      %r5, 16(%r3)
    evstdd      %r6, 24(%r3)
    evstdd      %r7, 32(%r3)
    evstdd      %r8, 40(%r3)
    evstdd      %r9, 48(%r3)
    evstdd      %r10, 56(%r3)
    evstdd      %r11, 64(%r3)
    evstdd      %r12, 72(%r3)
    evstdd      %r14, 80(%r3)
    evstdd      %r15, 88(%r3)
    evstdd      %r16, 96(%r3)
    evstdd      %r17, 104(%r3)
    evstdd      %r18, 112(%r3)
    evstdd      %r19, 120(%r3)
    evstdd      %r20, 128(%r3)
    evstdd      %r21, 136(%r3)
    evstdd      %r22, 144(%r3)
    evstdd      %r23, 152(%r3)
    evstdd      %r24, 160(%r3)
    evstdd      %r25, 168(%r3)
    evstdd      %r26, 176(%r3)
    evstdd      %r27, 184(%r3)
    evstdd      %r28, 192(%r3)
    evstdd      %r29, 200(%r3)
    evstdd      %r30, 208(%r3)
    evstdd      %r31, 216(%r3)
#else
    /* z1 has no e_stmvgprw. The same stores cover every VLE CPU. */
    port_stw    %r0, 0x20, %r1
    port_stw    %r3, 0x24, %r1
    port_stw    %r4, 0x28, %r1
    port_stw    %r5, 0x2C, %r1
    port_stw    %r6, 0x30, %r1
    port_stw    %r7, 0x34, %r1
    port_stw    %r8, 0x38, %r1
    port_stw    %r9, 0x3C, %r1
    port_stw    %r10, 0x40, %r1
    port_stw    %r11, 0x44, %r1
    port_stw    %r12, 0x48, %r1
    port_stmw
#endif

    port_add    %r3, %r1, portCTX_BYTES
    port_stw    %r3, 0, %r1

    mfsrr0      %r3
    port_stw    %r3, 0x08, %r1
    mfsrr1      %r3
    port_stw    %r3, 0x0C, %r1
    mfcr        %r3
    port_stw    %r3, 0x10, %r1
    mflr        %r3
    port_stw    %r3, 0x14, %r1
    mfctr       %r3
    port_stw    %r3, 0x18, %r1
    mfxer       %r3
    port_stw    %r3, 0x1C, %r1

#if ( portE200_SAVE_SPEFSCR == 1 )
    mfspr       %r3, 512
    port_stw    %r3, portCTX_SPEFSCR_BYTE, %r1
#endif

    /* pxCurrentTCB->pxTopOfStack = r1 */
    port_la     %r3, pxCurrentTCB
    port_lwz    %r3, 0, %r3
    port_stw    %r1, 0, %r3

    /* Run the handler on the start-up stack, which main() no longer uses */
    port_la     %r1, __SP_INIT
    port_add    %r1, %r1, -16
    port_li     %r3, 0
    port_stw    %r3, 0, %r1

    /* Handlers must not call a task critical section. */
    port_la     %r3, ulPortInterruptNesting
    port_lwz    %r4, 0, %r3
    port_add    %r4, %r4, 1
    port_stw    %r4, 0, %r3

    /* Reading IACKR acknowledges the interrupt and gives the address of its
       entry in the vector table */
    port_lis_ha %r3, INTC_IACKR
    port_lwz_sym %r3, INTC_IACKR, %r3
    port_lwz    %r3, 0, %r3
    port_mtlr   %r3
    port_blrl

    /* End of interrupt */
    mbar
    port_li     %r4, 0
    port_lis_ha %r3, INTC_EOIR
    port_stw_sym %r4, INTC_EOIR, %r3

    port_la     %r3, ulPortInterruptNesting
    port_lwz    %r4, 0, %r3
    port_add    %r4, %r4, -1
    port_stw    %r4, 0, %r3

    /* Switch to another task if the handler asked for it */
    port_la     %r3, ulPortYieldRequired
    port_lwz    %r4, 0, %r3
    port_cmp0   %r4
    port_beq    vPortRestoreContext
    port_li     %r4, 0
    port_stw    %r4, 0, %r3
    port_bl     vTaskSwitchContext

vPortRestoreContext:
    port_la     %r3, pxCurrentTCB
    port_lwz    %r3, 0, %r3
    port_lwz    %r1, 0, %r3

#if ( portE200_SAVE_SPEFSCR == 1 )
    port_lwz    %r3, portCTX_SPEFSCR_BYTE, %r1
    mtspr       512, %r3
#endif

    port_lwz    %r3, 0x10, %r1
    mtcr        %r3
    port_lwz    %r3, 0x14, %r1
    port_mtlr   %r3
    port_lwz    %r3, 0x18, %r1
    mtctr       %r3
    port_lwz    %r3, 0x1C, %r1
    mtxer       %r3
    port_lwz    %r3, 0x08, %r1
    mtsrr0      %r3
    port_lwz    %r3, 0x0C, %r1
    mtsrr1      %r3

#if ( portE200_SAVE_SPE_UPPER == 1 )
    port_add    %r3, %r1, portCTX_SPE_BASE
    evldd       %r0, 0(%r3)
    evldd       %r4, 8(%r3)
    evldd       %r5, 16(%r3)
    evldd       %r6, 24(%r3)
    evldd       %r7, 32(%r3)
    evldd       %r8, 40(%r3)
    evldd       %r9, 48(%r3)
    evldd       %r10, 56(%r3)
    evldd       %r11, 64(%r3)
    evldd       %r12, 72(%r3)
    evldd       %r14, 80(%r3)
    evldd       %r15, 88(%r3)
    evldd       %r16, 96(%r3)
    evldd       %r17, 104(%r3)
    evldd       %r18, 112(%r3)
    evldd       %r19, 120(%r3)
    evldd       %r20, 128(%r3)
    evldd       %r21, 136(%r3)
    evldd       %r22, 144(%r3)
    evldd       %r23, 152(%r3)
    evldd       %r24, 160(%r3)
    evldd       %r25, 168(%r3)
    evldd       %r26, 176(%r3)
    evldd       %r27, 184(%r3)
    evldd       %r28, 192(%r3)
    evldd       %r29, 200(%r3)
    evldd       %r30, 208(%r3)
    evldd       %r31, 216(%r3)
    evldd       %r3, portCTX_R3_BYTE(%r1)
#else
    port_lmw
    port_lwz    %r0, 0x20, %r1
    port_lwz    %r4, 0x28, %r1
    port_lwz    %r5, 0x2C, %r1
    port_lwz    %r6, 0x30, %r1
    port_lwz    %r7, 0x34, %r1
    port_lwz    %r8, 0x38, %r1
    port_lwz    %r9, 0x3C, %r1
    port_lwz    %r10, 0x40, %r1
    port_lwz    %r11, 0x44, %r1
    port_lwz    %r12, 0x48, %r1
    port_lwz    %r3, 0x24, %r1
#endif

    port_add    %r1, %r1, portCTX_BYTES
    port_rfi
