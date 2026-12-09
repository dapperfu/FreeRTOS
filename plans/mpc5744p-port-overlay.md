# MPC5744P port overlay

The kernel stays the official `FreeRTOS/Source` submodule (`.gitmodules`). Nothing from the copied `tasks.c` / `queue.c` / headers in the DEVKIT example is vendored. The port and demo are new files in this repo, so `git merge upstream/main` plus a submodule bump does not touch them.

## Layout

- `portable/PPC_e200/` — VLE e200 port. The same sources build with GCC and Clang, so there is no compiler directory. `chips/MPC5744P/` holds the INTC and PIT. The architecture files do not include `MPC5744P.h`. Yield is INTC software vector 0. The tick is PIT channel 0, vector 226. `configE200_SAVE_SPEFSCR` saves SPR 512 when the build uses hard float.
- `FreeRTOS/Demo/MPC5744P_GCC/` — board demo only: startup/mode entry, interrupt table, UART, and a counter task. No XCP, CAN, or ADC. One `FreeRTOSConfig.h` covers dynamic or static allocation and a periodic or tickless tick. The makefile switches are `STATIC=1` and `TICKLESS=1`.
- Kernel sources and, for a dynamic build, `heap_4.c` are compiled from `FreeRTOS/Source` (submodule must be checked out). Device headers, linker script, and `make/include.mk` stay in the examples repo. The demo Makefile sets `E200MK_DIR` to `DEVKIT-MPC5744P-Examples` (override on the command line) and adds `-I` for `FreeRTOS/Source/include`, `portable/PPC_e200`, and `portable/PPC_e200/chips/MPC5744P`.

## Weekly sync

Add `upstream` → `https://github.com/FreeRTOS/FreeRTOS.git` if it is missing. The steps are also in `portable/PPC_e200/README.md`:

1. `git fetch upstream && git merge upstream/main`
2. `git submodule update --init FreeRTOS/Source` (follow the pointer upstream just merged)
3. Rebuild the demo. Port files are not inside the submodule, so they are not reset.

Do not commit the unrelated dirty submodule pointers already in the worktree.

## Out of scope

XCP sources, A2L, and the copied kernel tree under the example's `FreeRTOS/` directory.
