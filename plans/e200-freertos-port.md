# FreeRTOS e200 port

Turn the existing MPC5744P overlay into one VLE e200 port that matches FreeRTOS layout: shared architecture code, an MPC5744P chip layer only where the INTC and PIT differ, and one demo that builds static or dynamic allocation with a periodic tick or tickless idle. The kernel submodule stays unmodified.

The source note stops in the middle of the responsibility table. The choices below finish that table. Where the illustrative tree and FreeRTOS practice disagree, FreeRTOS practice wins.

## What already exists

- Kernel submodule `FreeRTOS/Source` is FreeRTOS V11.3.3. Official PowerPC ports are only `FreeRTOS/Source/portable/GCC/PPC405_Xilinx` and `FreeRTOS/Source/portable/GCC/PPC440_Xilinx`. Both are classic Xilinx PowerPC, tied to the Xilinx standalone library. They are not a template for Book E / VLE.
- The clean split to copy is `FreeRTOS/Source/portable/GCC/RISC-V`: one architecture port, chip details selected by an include path, tick setup overridable. Tickless follows `FreeRTOS/Source/portable/GCC/ARM_CM4F/port.c`: `portSUPPRESS_TICKS_AND_SLEEP` calls `vPortSuppressTicksAndSleep`, which uses `eTaskConfirmSleepModeStatus` and `vTaskStepTick`. `FreeRTOSConfig.h` lives in the demo, never under `portable/`. Heap files stay in `FreeRTOS/Source/portable/MemMang/`. Clang is not a separate compiler directory: `FreeRTOS/Source/portable/ARMClang/Use-the-GCC-ports.txt` says to use the GCC port.
- This repo already has the overlay the kernel merge must not overwrite: `portable/GCC/MPC57xx` and `FreeRTOS/Demo/MPC5744P_GCC`. The port includes `MPC5744P.h`, hardcodes INTC `0xFC040020` / `0xFC040030` in `portasm.S`, and has no tickless path. The demo is dynamic allocation, periodic PIT tick, `heap_4.c` from the submodule.
- Seven of the eight DEVKIT trees share that same VLE port (PIT channel 0, vector 226, software-interrupt yield, MSR[EE] critical sections, 0xA0 GPR frame, no nesting). HeartBeatCAN is the outlier: STM tick, `configUSE_TICKLESS_IDLE` 2, and a forked `tasks.c` (`xTaskAdvanceTicks`). Those trees are evidence, not the source of the port. They are not edited.

## Layout

```
portable/GCC/PPC_e200/
  port.c
  portmacro.h
  portasm.S
  README.md
  chips/MPC5744P/
    freertos_e200_chip.h
    portchip.c
FreeRTOS/Demo/MPC5744P_GCC/    existing demo, makefile and config updated
```

No `LLVM/` tree, no `core/e200z*`, no `chips/*/static-tick*` copies, no second `MemMang/`, no `portable/example/`. Empty core directories are not created. The directory name `PPC_e200` matches `PPC405_Xilinx` and `PPC440_Xilinx`. The port stays in this repo, outside the `FreeRTOS/Source` submodule, so an upstream kernel merge does not delete it. An eventual upstream submission would be `Source/portable/GCC/PPC_e200/` (or a partner-port repo). This work does not put files inside the submodule and does not register a CMake port id there.

## Responsibility split

- **Common e200 port.** Types, stack growth, EABI frame, MSR[EE] critical sections, yield sequencing, IVOR4 save/restore, switch only on the way out of an interrupt, tickless state machine. Files: `port.c`, `portmacro.h`, `portasm.S`.
- **Compiler ABI.** One VLE source set for clang (`powerpc-unknown-eabi`) and NXP GCC (`powerpc-eabivle`). Callee-saved r14–r31 plus the volatile set an interrupt must save. r2 and r13 stay the startup small-data bases and are not saved per task. r3 is the task parameter. Return from an interrupt is `se_rfi`.
- **Core-specific code.** None as a directory. The first core is the MPC5744P e200z4251n3: VLE, 32-bit GPRs, scalar single-precision in the GPRs, no SPE upper halves. SPEFSCR (SPR 512) is saved only when `configE200_SAVE_SPEFSCR` is 1, the same idea as `configUSE_FPU` on the PPC405 port. The demo turns it on because the toolchain build uses `-mhard-float`. Integer-only cores leave it 0 and never touch that SPR. A later SPE core (z3, z6, z7 upper halves) would add a context-extension header and a larger frame. That is not built now.
- **Chip-specific code.** INTC acknowledge and end-of-interrupt addresses, software-interrupt yield registers, PIT channel 0 program/stop/read, tick vector 226, yield vector 0. `portasm.S` includes `freertos_e200_chip.h` from the chip include path, the same pattern as the RISC-V chip header. `port.c` does not include `MPC5744P.h`.
- **Tick vs tickless, static vs dynamic.** Config flags and the demo link line, not four trees. Default demo: dynamic allocation, periodic tick. `make TICKLESS=1` sets `configUSE_TICKLESS_IDLE` to 1. `make STATIC=1` sets static allocation on, dynamic allocation off, drops `heap_4.c`, and supplies `vApplicationGetIdleTaskMemory`. Both switches together are the fourth build. Timers stay off, so timer-task static memory is not required.

Startup, the IVOR table, PIT clock gating in `MC_ME`, and the UART task stay in the demo. The port's contract, written in the README: IVPR points at the demo table, IVOR4 branches to `IVOR4_Handler`, INTC is in software vector mode, vector 0 is `vPortYieldISR`, vector 226 is `vPortTickISR`, the PIT clock is on before `vTaskStartScheduler`, and `__SP_INIT` is the interrupt stack. Handlers do not nest. Application ISRs use the FromISR API.

## Behavior to keep and defects to fix

Keep the working model from the overlay: every IVOR4 saves the 0xA0 GPR frame on the task stack, runs the C handler on the startup stack with `MSR[EE]` clear, and calls `vTaskSwitchContext` only if `ulPortYieldRequired` is set. Yield remains INTC software interrupt 0 so IVOR8 can stay the semihosting slot the demo already uses. The periodic tick remains PIT_0 channel 0. Do not switch the tick to the decrementer: `wait` stops the core clock, and the decrementer stops with it. The PIT is on the peripheral bridge clock and keeps running.

Fix these, which are in the overlay and in the seven copied ports:

- `vPortYield` waits on SSCIR CLR (`0x01`). CLR reads as 0; SET (`0x02`) is the bit that reads back as pending. Wait on SET so code after `portYIELD()` does not continue in the same task until the interrupt is taken.
- `wrteei` in `portDISABLE_INTERRUPTS` / `portENABLE_INTERRUPTS` has no `"memory"` clobber. Add it so the compiler does not move loads and stores across the mask.
- `portBYTE_ALIGNMENT` is 8 while `pxPortInitialiseStack` aligns to 16. Set the macro to 16 so it matches the frame.
- `TickType_t` is a hardcoded `uint32_t`. Honor `configTICK_TYPE_WIDTH_IN_BITS` the way the ARM ports do, and keep `portTICK_TYPE_IS_ATOMIC` at 1 for a 32-bit tick.
- `vPortEnterCritical` can enable interrupts if a handler calls a task API, because `uxCriticalNesting` is 0 inside an ISR. Count interrupt entries in the IVOR4 path and `configASSERT` that a critical section is not entered from that path.

## Tickless idle

Implement `vPortSuppressTicksAndSleep` in `port.c` when `configUSE_TICKLESS_IDLE` is 1. Use the kernel helpers only: `eTaskConfirmSleepModeStatus` and `vTaskStepTick`. Do not copy HeartBeatCAN's `xTaskAdvanceTicks` or edit `tasks.c`, `queue.c`, or `list.c`.

Chip operations in `portchip.c`: stop PIT channel 0, program a compare interval from the expected idle time, read the remaining count, and restore the periodic load value. The suppress function enables interrupts and executes `wait`. Before that instruction is written, check the e200z4 core reference manual for whether SRR0 after an interrupt taken during `wait` points at `wait` or at the next instruction. If it points at `wait`, the port's wake path skips that instruction. That adjustment stays in the port.

The e200z4 core reference manual, section 8.2, says the return program counter points at the instruction after `wait`. VLE encodes `wait` as `0x7C00007C`. The port does not adjust SRR0.

## Demo and verification

Update `FreeRTOS/Demo/MPC5744P_GCC/Makefile` so `PORT` is `portable/GCC/PPC_e200` plus `chips/MPC5744P`. Keep `E200MK_DIR` pointed at DEVKIT-MPC5744P-Examples for the toolchain, linker script, and device headers.

Build all four combinations with the default clang toolchain, and with `TOOLCHAIN=gcc` when that compiler is installed:

- `make`
- `make TICKLESS=1`
- `make STATIC=1`
- `make STATIC=1 TICKLESS=1`

On-target execution happens only if a debug probe is already available. Debugging uses that probe. The eight DEVKIT example trees are left as they are.

## Commits

Do not stage the unrelated work already in the index (`.gitmodules`, `plans/.cursor/rules`, `plans/chatgpt_port_matrix_chatgpt.md`). Do not commit inside `FreeRTOS/Source`.

Commit with the message in `.cursor/rules/git/commit-format.mdc`: at most three sentences, then the tilde line and the attribution trailer. There is no `reqs/` directory, so there is no `Requirements:` line. Repository-local `user.name` and `user.email` follow `.cursor/rules/git/user-config.mdc`, with the model name `Grok 4.7`. One file per commit unless the files cannot build apart (the renamed port plus the demo makefile path; `port.c` with `portmacro.h` when the frame changes; chip header with the assembly that includes it; a plan TODO checkoff with the change that completes it). Push only if `origin` accepts the branch.

## Out of scope

Other e200 cores, other chips, SPE upper-half context, interrupt nesting, an INTC priority ceiling, kernel changes, CMake registration inside the submodule, rewriting the eight DEVKIT applications, and new tooling.
