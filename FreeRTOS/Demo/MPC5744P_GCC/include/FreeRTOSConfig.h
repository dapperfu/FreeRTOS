/*
 * FreeRTOS configuration for the MPC5744P UART demo.
 */
#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

/* Clocks set up by system160mhz(): 160 MHz system clock, PBRIDGE (the PIT
 * clock) = system clock / 4. */
#define configCPU_CLOCK_HZ                       160000000UL
#define configPIT_CLOCK_HZ                       40000000UL
#define configTICK_RATE_HZ                       1000U

#define configUSE_PREEMPTION                     1
#define configUSE_TIME_SLICING                   1
#define configUSE_PORT_OPTIMISED_TASK_SELECTION  0
#ifndef configUSE_TICKLESS_IDLE
#define configUSE_TICKLESS_IDLE                  0
#endif
#define configMAX_PRIORITIES                     5
#define configMINIMAL_STACK_SIZE                 256     /* words; a saved context is 40 */
#define configMAX_TASK_NAME_LEN                  12
#define configTICK_TYPE_WIDTH_IN_BITS            TICK_TYPE_WIDTH_32_BITS

/* The demo is built with -mhard-float. Scalar single precision uses the
 * GPRs, and SPEFSCR holds the rounding mode. */
#define configE200_SAVE_SPEFSCR                  1
#define configIDLE_SHOULD_YIELD                  1
#define configUSE_TASK_NOTIFICATIONS             1
#define configUSE_MUTEXES                        1
#define configUSE_RECURSIVE_MUTEXES              0
#define configUSE_COUNTING_SEMAPHORES            0
#define configQUEUE_REGISTRY_SIZE                0
#define configENABLE_BACKWARD_COMPATIBILITY      0

/* Memory. make STATIC=1 selects static allocation and drops heap_4.
 * Otherwise heap_4 provides configTOTAL_HEAP_SIZE bytes from .bss. */
#ifndef configSUPPORT_STATIC_ALLOCATION
#define configSUPPORT_STATIC_ALLOCATION          0
#endif
#ifndef configSUPPORT_DYNAMIC_ALLOCATION
#define configSUPPORT_DYNAMIC_ALLOCATION         1
#endif
#define configTOTAL_HEAP_SIZE                    ( 32U * 1024U )

/* Hooks */
#define configUSE_IDLE_HOOK                      0
#define configUSE_TICK_HOOK                      0
#if ( configSUPPORT_DYNAMIC_ALLOCATION == 1 )
#define configUSE_MALLOC_FAILED_HOOK             1
#else
#define configUSE_MALLOC_FAILED_HOOK             0
#endif
#define configCHECK_FOR_STACK_OVERFLOW           2

/* Not used */
#define configUSE_TIMERS                         0
#define configUSE_CO_ROUTINES                    0
#define configUSE_TRACE_FACILITY                 0
#define configGENERATE_RUN_TIME_STATS            0

/* API functions */
#define INCLUDE_vTaskDelay                       1
#define INCLUDE_xTaskDelayUntil                  1
#define INCLUDE_vTaskSuspend                     1   /* portMAX_DELAY blocks for ever */
#define INCLUDE_vTaskDelete                      0
#define INCLUDE_vTaskPrioritySet                 0
#define INCLUDE_uxTaskPriorityGet                0
#define INCLUDE_xTaskGetSchedulerState           1

/* Stop here, with interrupts disabled, when the kernel finds an error */
#define configASSERT( x )    do { if( !( x ) ) { __asm__ volatile ( "wrteei 0" ); for( ; ; ) { } } } while( 0 )

#endif /* FREERTOS_CONFIG_H */
