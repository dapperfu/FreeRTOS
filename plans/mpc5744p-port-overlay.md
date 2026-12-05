# MPC5744P port overlay

The kernel stays the official `FreeRTOS/Source` submodule (`.gitmodules`). Nothing from the copied `tasks.c` / `queue.c` / headers in the DEVKIT example is vendored. The port and demo are new files in this repo, so `git merge upstream/main` plus a submodule bump does not touch them.

## Layout

- `portable/GCC/MPC57xx/` — `port.c`, `portmacro.h`, `portasm.S` from the MPC5744P port in DEVKIT-MPC5744P-Examples. Directory name is the family; comments state the first target is the e200z4 VLE core on the MPC5744P (yield = INTC software vector 0, tick = PIT channel 0, vector 226, no SPE/FPU context). `port.c` includes `MPC5744P.h` for INTC/PIT registers.
- `FreeRTOS/Demo/MPC5744P_GCC/` — board demo only: startup/mode entry, interrupt table, UART, and a counter task. No XCP, CAN, or ADC. `FreeRTOSConfig.h` is trimmed to what this demo needs.
- Kernel sources and `heap_4.c` are compiled from `FreeRTOS/Source` (submodule must be checked out). Device headers, linker script, and `make/include.mk` stay in the examples repo. The demo Makefile sets `E200MK_DIR` to `DEVKIT-MPC5744P-Examples` (override on the command line) and adds `-I` for `FreeRTOS/Source/include` and `portable/GCC/MPC57xx`.

## Weekly sync

Add `upstream` → `https://github.com/FreeRTOS/FreeRTOS.git` if it is missing. Document in `portable/GCC/MPC57xx/README.md`:

1. `git fetch upstream && git merge upstream/main`
2. `git submodule update --init FreeRTOS/Source` (follow the pointer upstream just merged)
3. Rebuild the demo. Port files are not inside the submodule, so they are not reset.

Do not commit the unrelated dirty submodule pointers already in the worktree.

## Out of scope

XCP sources, A2L, and the copied kernel tree under the example's `FreeRTOS/` directory.
