/*
 * MPC5744P INTC and PIT operations for the e200 port.
 * The architecture port calls these. It does not include the device header.
 */
#include <stdint.h>

#include "FreeRTOS.h"
#include "task.h"

#include "freertos_e200_chip.h"

#define portREG8( address )     ( *( volatile uint8_t * ) ( uintptr_t ) ( address ) )
#define portREG16( address )    ( *( volatile uint16_t * ) ( uintptr_t ) ( address ) )
#define portREG32( address )    ( *( volatile uint32_t * ) ( uintptr_t ) ( address ) )

static uint8_t * prvYieldSscir( void )
{
    return ( uint8_t * ) ( uintptr_t ) ( portINTC_SSCIR_ADDRESS + portYIELD_VECTOR );
}

static void prvSetPriority( uint32_t ulVector, uint32_t ulPriority )
{
    portREG16( portINTC_PSR_ADDRESS + ( ulVector * 2U ) ) =
        ( uint16_t ) ( portINTC_PSR_CPU0 | ulPriority );
}

void vPortSetupYieldInterrupt( void )
{
    *prvYieldSscir() = ( uint8_t ) portINTC_SSCIR_CLR;
    prvSetPriority( portYIELD_VECTOR, portYIELD_PRIORITY );
    portREG32( portINTC_CPR_ADDRESS ) = 0U;
}

void vPortRequestYield( void )
{
    *prvYieldSscir() = ( uint8_t ) portINTC_SSCIR_SET;
}

uint32_t ulPortReadYieldStatus( void )
{
    return *prvYieldSscir();
}

void vPortYieldISR( void )
{
    *prvYieldSscir() = ( uint8_t ) portINTC_SSCIR_CLR;
    ulPortYieldRequired = 1UL;
}

uint32_t ulPortTimerCountsPerTick( void )
{
    return ( uint32_t ) ( configPIT_CLOCK_HZ / configTICK_RATE_HZ );
}

void vPortStopTickTimer( void )
{
    portREG32( portPIT_TCTRL_ADDRESS ) = 0U;
}

uint32_t ulPortTickTimerCurrent( void )
{
    return portREG32( portPIT_CVAL_ADDRESS );
}

BaseType_t xPortTickTimerExpired( void )
{
    BaseType_t xExpired = pdFALSE;

    if( ( portREG32( portPIT_TFLG_ADDRESS ) & portPIT_TFLG_TIF ) != 0U )
    {
        xExpired = pdTRUE;
    }

    return xExpired;
}

void vPortClearTickTimerExpired( void )
{
    portREG32( portPIT_TFLG_ADDRESS ) = portPIT_TFLG_TIF;
}

void vPortStartTickTimer( uint32_t ulClockCounts )
{
    configASSERT( ulClockCounts >= 1U );

    portREG32( portPIT_TCTRL_ADDRESS ) = 0U;
    portREG32( portPIT_LDVAL_ADDRESS ) = ulClockCounts - 1U;
    vPortClearTickTimerExpired();
    portREG32( portPIT_TCTRL_ADDRESS ) = portPIT_TCTRL_ENABLE;
}

void vPortSetTickTimerLoad( uint32_t ulClockCounts )
{
    configASSERT( ulClockCounts >= 1U );
    portREG32( portPIT_LDVAL_ADDRESS ) = ulClockCounts - 1U;
}

void vPortSetupTimerInterrupt( void )
{
    portREG32( portPIT_MCR_ADDRESS ) = portPIT_MCR_FRZ;
    vPortStartTickTimer( ulPortTimerCountsPerTick() );
    prvSetPriority( portTICK_VECTOR, portTICK_PRIORITY );
}

#if ( configUSE_TICKLESS_IDLE == 1 )
    extern volatile uint32_t ulPortTickISRRan;
#endif

void vPortTickISR( void )
{
    vPortClearTickTimerExpired();

    #if ( configUSE_TICKLESS_IDLE == 1 )
        ulPortTickISRRan = 1UL;
    #endif

    if( xTaskIncrementTick() != pdFALSE )
    {
        ulPortYieldRequired = 1UL;
    }
}
