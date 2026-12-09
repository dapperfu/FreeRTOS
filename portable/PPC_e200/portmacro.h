/*
 * FreeRTOS port for Power Architecture e200, VLE. The same sources build
 * with GCC and Clang. The first chip is the MPC5744P (e200z4251n3).
 * Yield is INTC software vector 0. The tick is PIT channel 0.
 *
 * How the port works:
 *  - Every external interrupt (IVOR4) saves the whole task context on the
 *    task's stack and runs its C handler on the start-up stack, with
 *    interrupts disabled (handlers do not nest).
 *  - A context switch is only made on the way out of an interrupt. A task
 *    yields by setting INTC software interrupt 0.
 *  - Critical sections clear MSR[EE]. A yield requested inside a critical
 *    section is taken when the section ends.
 *
 * Which registers are saved follows the compiler macros in portframe.h.
 * Generic e200z4 and e200z7 save SPE upper halves. e200z4251n3 does not.
 * SPEFSCR is saved for an SPE CPU, and otherwise when
 * configE200_SAVE_SPEFSCR is 1.
 */
#ifndef PORTMACRO_H
#define PORTMACRO_H

#include <stdint.h>

#ifndef configE200_SAVE_SPEFSCR
    #define configE200_SAVE_SPEFSCR    0
#endif

#include "portframe.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Type definitions */
#define portCHAR          char
#define portFLOAT         float
#define portDOUBLE        double
#define portLONG          long
#define portSHORT         short
#define portSTACK_TYPE    uint32_t
#define portBASE_TYPE     long

typedef portSTACK_TYPE   StackType_t;
typedef long             BaseType_t;
typedef unsigned long    UBaseType_t;

#if ( configTICK_TYPE_WIDTH_IN_BITS == TICK_TYPE_WIDTH_16_BITS )
    typedef uint16_t     TickType_t;
    #define portMAX_DELAY              ( ( TickType_t ) 0xffff )
#elif ( configTICK_TYPE_WIDTH_IN_BITS == TICK_TYPE_WIDTH_32_BITS )
    typedef uint32_t     TickType_t;
    #define portMAX_DELAY              ( ( TickType_t ) 0xffffffffUL )

    /* 32-bit tick type on a 32-bit architecture, so reads of the tick count
     * do not need a critical section. */
    #define portTICK_TYPE_IS_ATOMIC    1
#elif ( configTICK_TYPE_WIDTH_IN_BITS == TICK_TYPE_WIDTH_64_BITS )
    typedef uint64_t     TickType_t;
    #define portMAX_DELAY              ( ( TickType_t ) 0xffffffffffffffffULL )
#else
    #error configTICK_TYPE_WIDTH_IN_BITS set to unsupported tick type width.
#endif

/* Architecture. The initial frame is 16-byte aligned. */
#define portSTACK_GROWTH      ( -1 )
#define portTICK_PERIOD_MS    ( ( TickType_t ) 1000 / configTICK_RATE_HZ )
#define portBYTE_ALIGNMENT    16
#ifdef __VLE__
    #define portNOP()         __asm__ volatile ( "se_nop" )
#else
    #define portNOP()         __asm__ volatile ( "nop" )
#endif

/* Yield */
extern volatile uint32_t ulPortYieldRequired;
void vPortYield( void );

#define portYIELD()                   vPortYield()
#define portEND_SWITCHING_ISR( x )    do { if( ( x ) != pdFALSE ) { ulPortYieldRequired = 1UL; } } while( 0 )
#define portYIELD_FROM_ISR( x )       portEND_SWITCHING_ISR( x )

/* Critical sections */
void vPortEnterCritical( void );
void vPortExitCritical( void );
uint32_t ulPortSetInterruptMask( void );
void vPortClearInterruptMask( uint32_t ulState );

#define portDISABLE_INTERRUPTS()                  __asm__ volatile ( "wrteei 0" ::: "memory" )
#define portENABLE_INTERRUPTS()                   __asm__ volatile ( "wrteei 1" ::: "memory" )
#define portENTER_CRITICAL()                      vPortEnterCritical()
#define portEXIT_CRITICAL()                       vPortExitCritical()
#define portSET_INTERRUPT_MASK_FROM_ISR()         ulPortSetInterruptMask()
#define portCLEAR_INTERRUPT_MASK_FROM_ISR( x )    vPortClearInterruptMask( x )

#if ( configUSE_TICKLESS_IDLE == 1 )
    #ifndef portSUPPRESS_TICKS_AND_SLEEP
        extern void vPortSuppressTicksAndSleep( TickType_t xExpectedIdleTime );
        #define portSUPPRESS_TICKS_AND_SLEEP( xExpectedIdleTime )    vPortSuppressTicksAndSleep( xExpectedIdleTime )
    #endif
#endif

/* Task function macros */
#define portTASK_FUNCTION_PROTO( vFunction, pvParameters )    void vFunction( void * pvParameters )
#define portTASK_FUNCTION( vFunction, pvParameters )          void vFunction( void * pvParameters )

/* Interrupt handlers for the INTC vector table (software vector mode) */
void vPortYieldISR( void );   /* vector 0: software interrupt 0 */
void vPortTickISR( void );    /* vector 226: PIT_0 channel 0 */

#ifdef __cplusplus
}
#endif

#endif /* PORTMACRO_H */
