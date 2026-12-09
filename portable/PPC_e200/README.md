# e200 FreeRTOS port

VLE port for Power Architecture e200. The same `port.c`, `portmacro.h`, and `portasm.S` build with GCC and with Clang. There is no compiler directory. The first chip is the NXP MPC5744P (e200z4251n3) on the DEVKIT-MPC5744P.

The port stays in this repository, next to the `FreeRTOS/Source` submodule, so a merge of upstream FreeRTOS does not overwrite it.

## Layout

```
portable/PPC_e200/
  port.c            scheduler, critical sections, stack frame, tickless idle
  portmacro.h       types and MSR[EE] masks
  portasm.S         IVOR4 save and restore, VLE and Book E
  portframe.h       which registers the compiler macros select
  portchip.c        INTC yield and PIT channel 0, addresses from the chip header
  check_e200_cpus.py
  e200_cpu_tuples.txt
  chips/MPC5744P/
    freertos_e200_chip.h
```

There is no directory per core. Clang's `-mcpu=help` list is grouped by `check_e200_cpus.py`. Generic `e200z3`, `e200z4`, `e200z6`, and `e200z7` all define `__SPE__`, so they share the SPE frame. `e200z4251n3` does not define `__SPE__`. NXP GCC never defines `__SPE__`; `__PPCE200Z3__`, `__PPCE200Z6__`, and `__PPCE200Z7__` select the SPE frame there, and GCC `-mcpu=e200z4` stays on the 32-bit frame because that is how the MPC5744P demo is built.

`e200z4204n3` and `e200z210n3` preprocess as the same VLE integer tuples. This Clang build will not assemble them: it rejects every mnemonic until `reference/MPC5748G.md` records it. That is a missing allow-list, not a second port.

`FreeRTOSConfig.h` lives in the application. Heap files stay in `FreeRTOS/Source/portable/MemMang/`. `heap_4.c` is the dynamic allocator. Static allocation does not link a heap file.

## What the application must provide

- `IVPR` points at the application's vector table.
- IVOR4 branches to `IVOR4_Handler`.
- The INTC is in software vector mode (`HVEN0` clear).
- Vector 0 is `vPortYieldISR`. Vector 226 is `vPortTickISR`.
- The PIT clock is enabled in `MC_ME` before `vTaskStartScheduler`.
- `configPIT_CLOCK_HZ` is the PIT clock. On the demo that is the peripheral bridge clock, 40 MHz when the system clock is 160 MHz.
- `__SP_INIT` is the interrupt stack. Handlers do not nest, and they all share that stack.
- Startup sets `r2` and `r13`. The port does not save them per task.
- `MSR[EE]` stays clear until the first task starts.
- Application interrupt handlers use the FromISR API. They must not call `portENTER_CRITICAL`.

## Scheduling

Every external interrupt saves the task frame, runs the C handler on the startup stack with `MSR[EE]` clear, and calls `vTaskSwitchContext` only when `ulPortYieldRequired` is set. The 32-bit frame is 0xA0 bytes. An SPE frame is 0x110 bytes: the same special registers, then the saved general-purpose registers as big-endian doublewords. r2 and r13, including their SPE upper halves, stay the small-data bases and are not saved. A task yields by setting INTC software interrupt 0, which leaves IVOR8 free for the semihosting slot the demo already uses. Critical sections clear `MSR[EE]`. A yield requested inside a critical section is taken when the section ends.

The periodic tick is PIT_0 channel 0. `wait` stops the core clock, so the decrementer is not the tick. The PIT is on the peripheral bridge clock and keeps running.

`configE200_SAVE_SPEFSCR` defaults to 0. Set it to 1 when a non-SPE build uses hard float. The demo does, because scalar single precision keeps its rounding mode in SPEFSCR (SPR 512). An SPE CPU always saves SPEFSCR.

## Tickless idle and allocation

These are configuration switches, not extra ports. The demo makefile accepts:

```
make
make TICKLESS=1
make STATIC=1
make STATIC=1 TICKLESS=1
```

`TICKLESS=1` sets `configUSE_TICKLESS_IDLE` to 1. Idle then calls `vPortSuppressTicksAndSleep`, which programs PIT channel 0 for the idle interval and executes `wait`. The e200z4 reference manual, section 8.2, says the return address is the instruction after `wait`. The kernel's `vTaskStepTick` advances the tick. `tasks.c` is not modified.

`STATIC=1` sets static allocation on, dynamic allocation off, omits `heap_4.c`, and the demo provides `vApplicationGetIdleTaskMemory`. Timers are off, so the timer task does not need static memory.

Add `TOOLCHAIN=gcc` to any of those lines to build with NXP GCC. The default toolchain is Clang.

## Another chip

Add `chips/<part>/freertos_e200_chip.h` and put that directory on the include path. `portchip.c` stays the one INTC and PIT driver. A second driver is written only when that part's manual describes different register operations, and it implements the same functions. `port.c` does not include a device header. The part's core is whichever Clang `-mcpu` the manual names, which selects the frame above. Static, dynamic, tick, and tickless stay the four makefile switches. They are not four copies of the port.

`python3 portable/PPC_e200/check_e200_cpus.py --matrix <clang>` compiles `port.c` for each of those four switches on one CPU of every tuple.

## Limits

- No interrupt nesting and no INTC priority ceiling. `configMAX_SYSCALL_INTERRUPT_PRIORITY` is not used.
- The interrupt stack is the startup stack at `__SP_INIT`.
- `e200z4204n3` and `e200z210n3` do not assemble with the Clang that looks for `reference/MPC5748G.md`.

## Weekly sync with upstream

`upstream` is `https://github.com/FreeRTOS/FreeRTOS.git`.

1. `git fetch upstream && git merge upstream/main`
2. `git submodule update --init FreeRTOS/Source` so the kernel matches the pointer that merge brought in
3. Rebuild `FreeRTOS/Demo/MPC5744P_GCC`

Leave unrelated submodule pointer changes unstaged. This port is not inside `FreeRTOS/Source`, so that update does not reset it.
