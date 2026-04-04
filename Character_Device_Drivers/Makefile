# Character Device Driver Module
BBB_KERNEL  := /home/looonlinux/word/bbb/kernelbuildscripts/KERNEL
TOOLCHAIN   := /home/looonlinux/word/bbb/kernelbuildscripts/dl/gcc-8.5.0-nolibc/arm-linux-gnueabi/bin/arm-linux-gnueabi-
BUILD_DIR   := $(shell pwd)/build

EXTRA_CFLAGS := -Wall
obj-m        := character_device.o

all:
	mkdir -p $(BUILD_DIR)
	make ARCH=arm CROSS_COMPILE=$(TOOLCHAIN) -C $(BBB_KERNEL) M=$(shell pwd) modules
	mv -f *.ko *.o *.mod *.symvers *.order $(BUILD_DIR)/ 2>/dev/null || true
	mv -f .tmp_versions $(BUILD_DIR)/ 2>/dev/null || true
	@echo ">>> Build output moved to $(BUILD_DIR)"

clean:
	make ARCH=arm CROSS_COMPILE=$(TOOLCHAIN) -C $(BBB_KERNEL) M=$(shell pwd) clean
	rm -rf $(BUILD_DIR)
	@echo ">>> Cleaned successfully"