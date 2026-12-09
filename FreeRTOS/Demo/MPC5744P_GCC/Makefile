########################################################################
# MPC5744P FreeRTOS UART demo
#
# Kernel objects come from the FreeRTOS/Source submodule. The e200 port
# lives in portable/PPC_e200 and is the same source for GCC and Clang.
# Device headers, the linker script, and the toolchain rules come from
# DEVKIT-MPC5744P-Examples.
#
#   make                         dynamic allocation, periodic tick, clang
#   make TICKLESS=1              dynamic allocation, tickless idle
#   make STATIC=1                static allocation, periodic tick
#   make STATIC=1 TICKLESS=1     static allocation, tickless idle
#   make TOOLCHAIN=gcc           NXP GCC instead of clang
#   make E200MK_DIR=/path/to/DEVKIT-MPC5744P-Examples
########################################################################

MCU := MPC5744P

# This file, then the FreeRTOS repo root (parent of FreeRTOS/ and portable/).
DEMO_DIR := $(abspath $(dir $(lastword $(MAKEFILE_LIST))))
FREERTOS_REPO := $(abspath $(DEMO_DIR)/../../..)

ifndef E200MK_DIR
E200MK_DIR := $(abspath $(FREERTOS_REPO)/../DEVKIT-MPC5744P-Examples)
endif

KERNEL := $(FREERTOS_REPO)/FreeRTOS/Source
PORT := $(FREERTOS_REPO)/portable/PPC_e200
CHIP := $(PORT)/chips/MPC5744P

SRC_C := $(KERNEL)/tasks.c
SRC_C += $(KERNEL)/queue.c
SRC_C += $(KERNEL)/list.c
SRC_C += $(PORT)/port.c
SRC_C += $(PORT)/portchip.c
SRC_S := $(PORT)/portasm.S

ifdef STATIC
SYMBOLS += configSUPPORT_STATIC_ALLOCATION=1
SYMBOLS += configSUPPORT_DYNAMIC_ALLOCATION=0
else
SRC_C += $(KERNEL)/portable/MemMang/heap_4.c
endif

ifdef TICKLESS
SYMBOLS += configUSE_TICKLESS_IDLE=1
endif

# include/ holds FreeRTOSConfig.h and symlinks to the MPC5744P device
# headers in DEVKIT-MPC5744P-Examples. include.mk adds that directory.
# The chip directory is on the assembler path so portasm.S can include
# freertos_e200_chip.h.
INCLUDE := $(KERNEL)/include
INCLUDE += $(PORT)
INCLUDE += $(CHIP)

include $(E200MK_DIR)/make/include.mk

# Clang's e200 CPU list has to keep matching e200_cpu_tuples.txt. A new CPU
# that preprocesses to an unknown context fails here instead of silently
# using the MPC5744P frame.
ifeq ($(TOOLCHAIN),llvm)
ifeq ($(filter clean list,$(MAKECMDGOALS)),)
E200_CPU_CHECK := $(shell python3 $(PORT)/check_e200_cpus.py --check $(CC))
ifneq ($(E200_CPU_CHECK),ok)
$(error $(E200_CPU_CHECK))
endif
endif
endif
