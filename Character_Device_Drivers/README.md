# Character Device Driver

A basic Linux Kernel Module for BeagleBone Black (ARM), demonstrating how to create a character device with full file operations: `open`, `release`, `read`, and `write`.

---

## 📁 Project Structure

```
Character_Device_Drivers/
├── character_device.c   # Kernel module source code
├── dumy.c               # Extra practice file
├── Makefile             # Cross-compile build script for BBB
└── build/               # Build output directory (not tracked by git)
    ├── character_device.ko
    ├── character_device.o
    └── ...
```

---

## ⚙️ Prerequisites

| Requirement | Description |
|---|---|
| BeagleBone Kernel source | Located at `~/word/bbb/kernelbuildscripts/KERNEL` |
| ARM Toolchain | Located at `~/word/bbb/kernelbuildscripts/dl/gcc-8.5.0-nolibc/arm-linux-gnueabi/bin/` |
| BeagleBone Black | Connected via USB (IP: `192.168.7.2`) |

---

## 🔨 Build

```bash
# Build the module (output goes to build/)
make

# Clean all build artifacts
make clean
```

---

## 📤 Deploy to BeagleBone Black

After a successful build, copy the `.ko` file to the BBB:

```bash
scp build/character_device.ko debian@192.168.7.2:/home/debian/Learn
# Password: temppwd
```

---

## 🧪 Testing on BeagleBone Black

### Step 1: SSH into the BBB

```bash
ssh debian@192.168.7.2
# Password: temppwd
```

### Step 2: Navigate to the module directory

```bash
cd /home/debian/Learn
```

### Step 3: Load the driver into the kernel

```bash
sudo insmod character_device.ko
```

### Step 4: Verify the driver loaded successfully

```bash
# Check kernel log
dmesg | tail -n 5
# Expected: "Major is <number>", "Device file created at /dev/my_device"

# Confirm the device file was created
ls -l /dev/my_device

# List the loaded module
lsmod | grep character_device
```

### Step 5: Test Write

```bash
sudo sh -c 'echo "Hello Driver" > /dev/my_device'
dmesg | tail -n 5
# Expected log: "My Device is opened!" → "My Device is written!" → "My Device is released!"
```

### Step 6: Test Read

```bash
sudo cat /dev/my_device
dmesg | tail -n 5
# Expected log: "My Device is opened!" → "My Device is read!" → "My Device is released!"
```

### Step 7: Unload the driver

```bash
sudo rmmod character_device
dmesg | tail -n 2
# Expected: "Major number <number> is unregistered"
```

---

## 🖥️ Testing with a User-space C Application

Create `test_app.c` on the BBB:

```c
#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>

int main() {
    int fd;
    char write_buf[] = "Hello from user space!";
    char read_buf[100] = {0};

    fd = open("/dev/my_device", O_RDWR);
    if (fd < 0) {
        printf("Failed to open device! Try running with sudo.\n");
        return -1;
    }

    printf("Writing: %s\n", write_buf);
    write(fd, write_buf, strlen(write_buf));

    read(fd, read_buf, sizeof(read_buf));

    close(fd);
    return 0;
}
```

Compile and run:

```bash
gcc -o test_app test_app.c
sudo ./test_app
dmesg | tail -n 10
```

---

## 📋 Driver Flow Summary

```
insmod  → driverInit()  → alloc_chrdev_region → class_create → cdev_add → device_create → /dev/my_device

open()  → myOpen()    → log "My Device is opened!"
write() → myWrite()   → log "My Device is written!"
read()  → myRead()    → log "My Device is read!"
close() → myRelease() → log "My Device is released!"

rmmod   → driverExit() → device_destroy → cdev_del → class_destroy → unregister_chrdev_region
```