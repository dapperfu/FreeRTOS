########################################################################
# MPC5744P FreeRTOS UART demo
#
# Kernel objects come from the FreeRTOS/Source submodule. The MPC57xx port
# lives in portable/GCC/MPC57xx in this repository. Device headers, the
# linker script, and the toolchain rules come from DEVKIT-MPC5744P-Examples.
#
#   make                         Build with clang
#   make TOOLCHAIN=gcc           Build with NXP GCC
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
PORT := $(FREERTOS_REPO)/portable/GCC/MPC57xx

SRC_C := $(KERNEL)/tasks.c
SRC_C += $(KERNEL)/queue.c
SRC_C += $(KERNEL)/list.c
SRC_C += $(KERNEL)/portable/MemMang/heap_4.c
SRC_C += $(PORT)/port.c
SRC_S := $(PORT)/portasm.S

# include/ holds FreeRTOSConfig.h and symlinks to the MPC5744P device
# headers in DEVKIT-MPC5744P-Examples. include.mk adds that directory.
INCLUDE := $(KERNEL)/include
INCLUDE += $(PORT)

include $(E200MK_DIR)/make/include.mk
