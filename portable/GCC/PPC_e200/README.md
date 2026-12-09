# MPC57xx FreeRTOS port

GCC and clang port for the MPC57xx e200z4 VLE cores. The first board is the NXP DEVKIT-MPC5744P (e200z4251n3).

The port lives in this repository, next to the `FreeRTOS/Source` submodule. It is not inside the kernel tree, so a weekly merge of upstream FreeRTOS does not overwrite it.

Tick and yield on the MPC5744P:

- Yield: INTC software interrupt 0
- Tick: PIT_0 channel 0, interrupt vector 226
- No SPE and no floating-point registers are saved. The general-purpose registers are the whole task context.

`port.c` includes `MPC5744P.h` for the INTC and PIT registers. The demo supplies that header from DEVKIT-MPC5744P-Examples. `configPIT_CLOCK_HZ` must be the PIT clock (on the demo, the peripheral bridge clock, 40 MHz when the system clock is 160 MHz). Enable the PIT clock in `MC_ME` before `vTaskStartScheduler`.

Build the demo in `FreeRTOS/Demo/MPC5744P_GCC`. It compiles `tasks.c`, `queue.c`, `list.c`, and `portable/MemMang/heap_4.c` from the checked-out kernel submodule.

## Weekly sync with upstream

`upstream` is `https://github.com/FreeRTOS/FreeRTOS.git`.

1. `git fetch upstream && git merge upstream/main`
2. `git submodule update --init FreeRTOS/Source` so the kernel matches the pointer that merge brought in
3. Rebuild `FreeRTOS/Demo/MPC5744P_GCC`

Leave unrelated submodule pointer changes unstaged. This port is not inside `FreeRTOS/Source`, so that update does not reset it.
