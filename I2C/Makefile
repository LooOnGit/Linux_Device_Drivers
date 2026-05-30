# Character Device Driver Module
BBB_KERNEL  := /home/loo/Kernel/kernelbuildscripts/KERNEL
TOOLCHAIN   := /home/loo/Kernel/kernelbuildscripts/dl/gcc-8.5.0-nolibc/arm-linux-gnueabi/bin/arm-linux-gnueabi-
BUILD_DIR   := $(shell pwd)/build

EXTRA_CFLAGS := -Wall
CFLAGS_REMOVE_i2c.o = -pg
obj-m        := i2c.o

all:
	make ARCH=arm CROSS_COMPILE=$(TOOLCHAIN) -C $(BBB_KERNEL) M=$(shell pwd) modules

clean:
	make ARCH=arm CROSS_COMPILE=$(TOOLCHAIN) -C $(BBB_KERNEL) M=$(shell pwd) clean