/*
 * MPC5744P addresses for the e200 port. Included from C and from portasm.S.
 * INTC_0 is at 0xFC040000. PIT_0 is at 0xFFF84000. Software vector mode.
 */
#ifndef FREERTOS_E200_CHIP_H
#define FREERTOS_E200_CHIP_H

#define portINTC_CPR_ADDRESS       0xFC040010
#define portINTC_IACKR_ADDRESS     0xFC040020
#define portINTC_EOIR_ADDRESS      0xFC040030
#define portINTC_SSCIR_ADDRESS     0xFC040040
#define portINTC_PSR_ADDRESS       0xFC040060

/* INTC_SSCIR: bit 1 is SET, bit 0 is CLR. CLR reads as 0. */
#define portINTC_SSCIR_SET         0x02
#define portINTC_SSCIR_CLR         0x01

/* INTC_PSR: PRC_SELN0 sends the interrupt to core 0. Priority 1 is the lowest. */
#define portINTC_PSR_CPU0          0x8000

#define portYIELD_VECTOR           0
#define portYIELD_PRIORITY         1
#define portTICK_VECTOR            226
#define portTICK_PRIORITY          2

/* PIT module on, timers stop in debug (FRZ). Channel 0 starts at offset 0x100. */
#define portPIT_MCR_ADDRESS        0xFFF84000
#define portPIT_MCR_FRZ            0x00000001
#define portPIT_LDVAL_ADDRESS      0xFFF84100
#define portPIT_CVAL_ADDRESS       0xFFF84104
#define portPIT_TCTRL_ADDRESS      0xFFF84108
#define portPIT_TFLG_ADDRESS       0xFFF8410C
#define portPIT_TCTRL_ENABLE       0x00000003
#define portPIT_TFLG_TIF           0x00000001

#endif /* FREERTOS_E200_CHIP_H */
