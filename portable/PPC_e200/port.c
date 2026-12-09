/*
 * FreeRTOS port for Power Architecture e200, VLE. The same sources build
 * with GCC and Clang.
 * The first chip is the MPC5744P. INTC and PIT registers live in the
 * chip layer. See portmacro.h for the scheduling model and portasm.S
 * for the interrupt entry.
 */
#include <string.h>

#include "FreeRTOS.h"
#include "task.h"

#include "freertos_e200_chip.h"

/* MSR[EE]: external interrupt enable */
#define portMSR_EE    0x00008000UL

/* Saved context, in 32-bit words from the stack pointer (see portasm.S) */
#define portCTX_WORDS        40
#define portCTX_BACKCHAIN    0
#define portCTX_SRR0         2
#define portCTX_SRR1         3
#define portCTX_LR           5
#define portCTX_R3           9
#define portCTX_SPEFSCR      37

/* Not zero until the scheduler starts, so that critical sections used before
 * then leave interrupts disabled. */
static UBaseType_t uxCriticalNesting = 0xAAAAAAAAUL;

/* Set to switch context on the way out of the current interrupt. */
volatile uint32_t ulPortYieldRequired = 0UL;

/* IVOR4 increments this around the C handler. A task critical section from
 * an interrupt would run wrteei 1 on the way out, because nesting starts at 0. */
volatile uint32_t ulPortInterruptNesting = 0UL;

/* portasm.S */
extern void vPortRestoreContext( void );

/* chips/<part>/portchip.c */
extern void vPortSetupYieldInterrupt( void );
extern void vPortRequestYield( void );
extern uint32_t ulPortReadYieldStatus( void );
extern void vPortSetupTimerInterrupt( void );

static uint32_t prvGetMSR( void )
{
    uint32_t ulMSR;

    __asm__ volatile ( "mfmsr %0" : "=r" ( ulMSR ) );
    return ulMSR;
}

static void prvTaskExitError( void )
{
    /* A task function must not return. */
    portDISABLE_INTERRUPTS();

    for( ; ; )
    {
    }
}

StackType_t * pxPortInitialiseStack( StackType_t * pxTopOfStack,
                                     TaskFunction_t pxCode,
                                     void * pvParameters )
{
    StackType_t * pxFrame;

    /* EABI allows 8 byte alignment. This frame is kept on a 16 byte boundary. */
    pxTopOfStack = ( StackType_t * ) ( ( ( uint32_t ) pxTopOfStack ) & ~0xFUL );

    /* The frame the task function sees as its caller's: a null back chain
     * and the word where the task function may save its LR. */
    pxTopOfStack -= 4;
    memset( pxTopOfStack, 0, 4 * sizeof( StackType_t ) );

    /* The context vPortRestoreContext loads. */
    pxFrame = pxTopOfStack - portCTX_WORDS;
    memset( pxFrame, 0, portCTX_WORDS * sizeof( StackType_t ) );
    pxFrame[ portCTX_BACKCHAIN ] = ( StackType_t ) pxTopOfStack;
    pxFrame[ portCTX_SRR0 ] = ( StackType_t ) pxCode;
    pxFrame[ portCTX_SRR1 ] = ( StackType_t ) ( prvGetMSR() | portMSR_EE );
    pxFrame[ portCTX_LR ] = ( StackType_t ) prvTaskExitError;
    pxFrame[ portCTX_R3 ] = ( StackType_t ) pvParameters;

    #if ( configE200_SAVE_SPEFSCR == 1 )
    {
        uint32_t ulSpefscr;

        __asm__ volatile ( "mfspr %0, 512" : "=r" ( ulSpefscr ) );
        pxFrame[ portCTX_SPEFSCR ] = ulSpefscr;
    }
    #endif

    return pxFrame;
}

BaseType_t xPortStartScheduler( void )
{
    portDISABLE_INTERRUPTS();

    vPortSetupYieldInterrupt();
    vPortSetupTimerInterrupt();

    uxCriticalNesting = 0UL;
    ulPortYieldRequired = 0UL;
    ulPortInterruptNesting = 0UL;

    /* Starts the first task, which enables interrupts. Does not return. */
    vPortRestoreContext();

    return pdFALSE;
}

void vPortEndScheduler( void )
{
    /* Not supported: there is nothing to return to. */
    configASSERT( pdFALSE );
}

void vPortYield( void )
{
    vPortRequestYield();

    /* With interrupts enabled, do not go on before the interrupt has been
     * taken: it clears the flag. Inside a critical section the interrupt
     * stays pending until the section ends. */
    if( ( prvGetMSR() & portMSR_EE ) != 0UL )
    {
        while( ( ulPortReadYieldStatus() & portINTC_SSCIR_SET ) != 0U )
        {
        }
    }
}

void vPortEnterCritical( void )
{
    portDISABLE_INTERRUPTS();
    configASSERT( ulPortInterruptNesting == 0UL );
    uxCriticalNesting++;
}

void vPortExitCritical( void )
{
    configASSERT( uxCriticalNesting != 0UL );
    uxCriticalNesting--;

    if( uxCriticalNesting == 0UL )
    {
        portENABLE_INTERRUPTS();
    }
}

uint32_t ulPortSetInterruptMask( void )
{
    uint32_t ulState = prvGetMSR() & portMSR_EE;

    portDISABLE_INTERRUPTS();
    return ulState;
}

void vPortClearInterruptMask( uint32_t ulState )
{
    if( ulState != 0UL )
    {
        portENABLE_INTERRUPTS();
    }
}
