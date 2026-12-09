/*
 * UART counter demo for the DEVKIT-MPC5744P.
 *
 * One task writes "counter=<n>" on LINFlexD_1 (OpenSDA, 19200 8N1) once
 * a second. The kernel comes from the FreeRTOS/Source submodule and the
 * e200 port from portable/PPC_e200. Device headers, the linker script, and
 * the toolchain makefile come from DEVKIT-MPC5744P-Examples.
 *
 * Fsys: 160 MHz PLL with a 40 MHz crystal. The PIT clock is 40 MHz.
 */
#include "FreeRTOS.h"
#include "task.h"

#include "derivative.h"
#include "project.h"
#include "mode_entry.h"
#include "uart.h"

#define COUNTER_PERIOD_MS   1000U
#define TASK_STACK_WORDS    512U

/* MPC57xx__Interrupt_Init.c */
extern void SetIVPR(unsigned int x);
extern void InitINTC(void);
extern void VTABLE(void);

static uint8_t counter;

static uint32_t format_counter(char *buf, uint8_t value)
{
    static const char prefix[] = "counter=";
    uint32_t n = 0;
    uint32_t i;

    for (i = 0; prefix[i] != '\0'; i++) {
        buf[n++] = prefix[i];
    }
    if (value >= 100U) {
        buf[n++] = (char)('0' + (value / 100U));
    }
    if (value >= 10U) {
        buf[n++] = (char)('0' + ((value / 10U) % 10U));
    }
    buf[n++] = (char)('0' + (value % 10U));
    buf[n++] = '\r';
    buf[n++] = '\n';
    return n;
}

static void counter_task(void *arg)
{
    TickType_t wake = xTaskGetTickCount();
    char line[16];
    uint8_t value;

    (void)arg;
    for (;;) {
        value = counter;
        uart_write(line, format_counter(line, value));
        vTaskDelayUntil(&wake, pdMS_TO_TICKS(COUNTER_PERIOD_MS));
        counter = (uint8_t)(value + 1U);
    }
}

/* Clocks of the peripherals in use: on in every run mode */
static void peri_clock_gating(void)
{
    MC_ME.RUN_PC[0].R = 0x00000000;    /* gate off clock for all RUN modes */
    MC_ME.RUN_PC[1].R = 0x000000FE;    /* enable peri clock for all RUN modes */

    MC_ME.PCTL30.B.RUN_CFG = 0x1;      /* PIT_0: FreeRTOS tick */
    MC_ME.PCTL91.B.RUN_CFG = 0x1;      /* LINFlexD_1 */
}

static void fatal(void)
{
    taskDISABLE_INTERRUPTS();
    for (;;) {
    }
}

#if ( configSUPPORT_DYNAMIC_ALLOCATION == 1 )
void vApplicationMallocFailedHook(void)
{
    fatal();
}
#endif

#if ( configSUPPORT_STATIC_ALLOCATION == 1 )
static StaticTask_t idle_tcb;
static StackType_t idle_stack[configMINIMAL_STACK_SIZE];

void vApplicationGetIdleTaskMemory(StaticTask_t **idle_tcb_buffer,
                                   StackType_t **idle_stack_buffer,
                                   configSTACK_DEPTH_TYPE *idle_stack_size)
{
    *idle_tcb_buffer = &idle_tcb;
    *idle_stack_buffer = idle_stack;
    *idle_stack_size = configMINIMAL_STACK_SIZE;
}
#endif

void vApplicationStackOverflowHook(TaskHandle_t task, char *name)
{
    (void)task;
    (void)name;
    fatal();
}

__attribute__ ((section(".text")))
int main(void)
{
    /* Exception vectors and INTC in software vector mode. Interrupts stay
     * disabled until the scheduler starts the first task. */
    SetIVPR((unsigned int)&VTABLE);
    InitINTC();

    peri_clock_gating();    /* takes effect at the mode transition below */
    system160mhz();         /* sysclk = 160 MHz */

    uart_init();
    uart_puts("\r\nMPC5744P FreeRTOS: counter on UART\r\n");

#if ( configSUPPORT_DYNAMIC_ALLOCATION == 1 )
    if (xTaskCreate(counter_task, "counter", TASK_STACK_WORDS, NULL,
                    tskIDLE_PRIORITY + 1U, NULL) != pdPASS) {
        fatal();
    }
#else
    {
        static StaticTask_t counter_tcb;
        static StackType_t counter_stack[TASK_STACK_WORDS];

        if (xTaskCreateStatic(counter_task, "counter", TASK_STACK_WORDS, NULL,
                              tskIDLE_PRIORITY + 1U, counter_stack,
                              &counter_tcb) == NULL) {
            fatal();
        }
    }
#endif

    vTaskStartScheduler();  /* does not return */

    fatal();
    return 0;
}
