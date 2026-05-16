# Character Device Driver Module
BBB_KERNEL  := /home/loo/Kernel/kernelbuildscripts/KERNEL
TOOLCHAIN   := /home/loo/Kernel/kernelbuildscripts/dl/gcc-8.5.0-nolibc/arm-linux-gnueabi/bin/arm-linux-gnueabi-
BUILD_DIR   := $(shell pwd)/build

EXTRA_CFLAGS := -Wall
obj-m        := sensor_vir.o

all:
	mkdir -p $(BUILD_DIR)
	make ARCH=arm CROSS_COMPILE=$(TOOLCHAIN) -C $(BBB_KERNEL) M=$(shell pwd) modules

clean:
	make ARCH=arm CROSS_COMPILE=$(TOOLCHAIN) -C $(BBB_KERNEL) M=$(shell pwd) clean