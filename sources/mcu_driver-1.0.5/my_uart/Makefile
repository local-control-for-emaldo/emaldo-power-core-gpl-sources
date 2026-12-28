# mcu_driver - Linux character driver for the on-board MCU over i.MX UART
# SPDX-License-Identifier: GPL-2.0-only

PROJ := mcu_driver
obj-m := $(PROJ).o
$(PROJ)-objs := mcu_drv.o din.o imx_uart.o

# Target kernel build tree. Override on the command line:
#   make KERNEL_DIR=/path/to/kernel-tree
KERNEL_DIR ?= /work/hp5000/hp5000-kernel
ARCH ?= arm
CROSS_COMPILE ?= arm-linux-gnueabihf-

all:
	$(MAKE) -C $(KERNEL_DIR) M=$(CURDIR) ARCH=$(ARCH) CROSS_COMPILE=$(CROSS_COMPILE) modules

clean:
	$(MAKE) -C $(KERNEL_DIR) M=$(CURDIR) ARCH=$(ARCH) CROSS_COMPILE=$(CROSS_COMPILE) clean

.PHONY: all clean
