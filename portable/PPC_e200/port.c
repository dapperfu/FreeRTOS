/*
 * FreeRTOS port for Power Architecture e200. The same sources build with
 * GCC and Clang. The saved frame follows portframe.h, so an SPE CPU and
 * a scalar CPU do not each get a port. INTC and PIT registers live in
 * the chip header. See portmacro.h and portasm.S.
 */
#include <string.h>

#include "FreeRTOS.h"
#include "task.h"

#include "freertos_e200_chip.h"

/* MSR[EE]: external interrupt enable */
#define portMSR_EE    0x00008000UL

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

/* portchip.c, addresses from the chip header */
extern void vPortSetupYieldInterrupt( void );
extern void vPortRequestYield( void );
extern uint32_t ulPortReadYieldStatus( void );
extern void vPortSetupTimerInterrupt( void );
extern uint32_t ulPortTimerCountsPerTick( void );
extern void vPortStopTickTimer( void );
extern uint32_t ulPortTickTimerCurrent( void );
extern BaseType_t xPortTickTimerExpired( void );
extern void vPortClearTickTimerExpired( void );
extern void vPortStartTickTimer( uint32_t ulClockCounts );
extern void vPortSetTickTimerLoad( uint32_t ulClockCounts );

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

    #if ( portE200_SAVE_SPEFSCR == 1 )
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

#if ( configUSE_TICKLESS_IDLE == 1 )

    volatile uint32_t ulPortTickISRRan = 0UL;

    void vPortSuppressTicksAndSleep( TickType_t xExpectedIdleTime )
    {
        uint32_t ulCountsPerTick;
        uint32_t ulMaxTicks;
        uint32_t ulSleepCounts;
        uint32_t ulCompleteTickPeriods;
        TickType_t xModifiableIdleTime;

        ulCountsPerTick = ulPortTimerCountsPerTick();
        configASSERT( ulCountsPerTick >= 2U );
        ulMaxTicks = 0xffffffffUL / ulCountsPerTick;

        if( ( uint64_t ) xExpectedIdleTime > ulMaxTicks )
        {
            xExpectedIdleTime = ( TickType_t ) ulMaxTicks;
        }

        portDISABLE_INTERRUPTS();

        if( eTaskConfirmSleepModeStatus() == eAbortSleep )
        {
            portENABLE_INTERRUPTS();
        }
        else
        {
            uint32_t ulCurrent;
            BaseType_t xExpired;

            vPortStopTickTimer();
            ulCurrent = ulPortTickTimerCurrent();
            xExpired = xPortTickTimerExpired();

            if( xExpired != pdFALSE )
            {
                /* This tick already expired while interrupts were masked.
                 * Drop it here and sleep for the remaining idle ticks. */
                vPortClearTickTimerExpired();
                ulSleepCounts = ulCountsPerTick * ( ( uint32_t ) xExpectedIdleTime - 1UL );
            }
            else
            {
                /* CVAL counts down. One more clock remains when CVAL is 0
                 * and the flag is not yet set, so the clocks left are CVAL + 1. */
                ulSleepCounts = ( ulCurrent + 1UL ) +
                                ( ulCountsPerTick * ( ( uint32_t ) xExpectedIdleTime - 1UL ) );
            }

            if( ulSleepCounts < 2UL )
            {
                vPortStartTickTimer( ulCountsPerTick );
                portENABLE_INTERRUPTS();
            }
            else
            {
                ulPortTickISRRan = 0UL;
                vPortStartTickTimer( ulSleepCounts );

                xModifiableIdleTime = xExpectedIdleTime;
                configPRE_SLEEP_PROCESSING( xModifiableIdleTime );

                if( xModifiableIdleTime > 0 )
                {
                    /* e200z4 reference manual, section 8.2: an interrupt taken
                     * during wait returns to the next instruction. VLE wait is
                     * opcode 0x7C00007C. The PIT keeps running; the core clock
                     * does not, so this is not the decrementer. */
                    __asm__ volatile ( "wrteei 1\n\twait\n\twrteei 0\n\t" ::: "memory" );
                }

                configPOST_SLEEP_PROCESSING( xExpectedIdleTime );

                vPortStopTickTimer();

                if( ( ulPortTickISRRan != 0UL ) || ( xPortTickTimerExpired() != pdFALSE ) )
                {
                    if( ulPortTickISRRan != 0UL )
                    {
                        /* The tick ISR already pended one tick. */
                        ulCompleteTickPeriods = ( uint32_t ) xExpectedIdleTime - 1UL;
                    }
                    else
                    {
                        vPortClearTickTimerExpired();
                        ulCompleteTickPeriods = ( uint32_t ) xExpectedIdleTime;
                    }

                    vPortStartTickTimer( ulCountsPerTick );
                }
                else
                {
                    uint32_t ulLeft = ulPortTickTimerCurrent() + 1UL;
                    uint32_t ulElapsed;
                    uint32_t ulRemainder;

                    if( ulLeft > ulSleepCounts )
                    {
                        ulLeft = ulSleepCounts;
                    }

                    ulElapsed = ( ( uint32_t ) xExpectedIdleTime * ulCountsPerTick ) - ulLeft;
                    ulCompleteTickPeriods = ulElapsed / ulCountsPerTick;
                    ulRemainder = ulCountsPerTick - ( ulElapsed % ulCountsPerTick );

                    if( ( ulRemainder < 2UL ) || ( ulRemainder > ulCountsPerTick ) )
                    {
                        ulRemainder = ulCountsPerTick;
                    }

                    /* This period uses the remainder. The next reload is one tick. */
                    vPortStartTickTimer( ulRemainder );
                    vPortSetTickTimerLoad( ulCountsPerTick );
                }

                if( ulCompleteTickPeriods > 0UL )
                {
                    vTaskStepTick( ( TickType_t ) ulCompleteTickPeriods );
                }

                portENABLE_INTERRUPTS();
            }
        }
    }

#endif /* configUSE_TICKLESS_IDLE */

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
