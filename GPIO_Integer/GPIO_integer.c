#include <linux/cdev.h>    //for character device
#include <linux/device.h>  //for device and class
#include <linux/fs.h>      //for file operation functions
#include <linux/gpio.h>    //for gpio functions
#include <linux/init.h>    //for macro __init and __exit
#include <linux/kernel.h>  //for printk
#include <linux/module.h>  //define information module authen, liences
#include <linux/uaccess.h> //for copy_to_user and copy_from_user

#define DEV_NAME "LOO_LED"
#define DEV_CLASS "LOO_class"

#define LED_GPIO 30
#define LOW 0
#define HIGH 1

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Loo");
MODULE_DESCRIPTION("A simple LED driver");
MODULE_VERSION("0.1");

static dev_t devNumber;
static struct class *looClass;
static struct device *looDevice;
static struct cdev looCdev;

// File operation function
static int looOpen(struct inode *inode, struct file *filep);
static int looRelease(struct inode *inode, struct file *filep);
static ssize_t looRead(struct file *file, char __user *buffer, size_t size,
                       loff_t *offset);
static ssize_t looWrite(struct file *file, const char __user *buffer,
                        size_t size, loff_t *offset);

// File operation structure
static struct file_operations looFops = {.owner = THIS_MODULE,
                                         .open = looOpen,
                                         .release = looRelease,
                                         .read = looRead,
                                         .write = looWrite};

// Called when the device is opened
static int looOpen(struct inode *inode, struct file *filep) {
  printk(KERN_INFO "%s: Device opened\n", DEV_NAME);
  return 0;
}

// Called when the device is closed
static int looRelease(struct inode *inodep, struct file *filep) {
  printk(KERN_INFO "%s: Device closed\n", DEV_NAME);
  return 0;
}

static ssize_t looRead(struct file *file, char __user *buffer, size_t size,
                       loff_t *offset) {
  char gpioState;
  char outputData[2];

  // Get LED State
  gpioState = gpio_get_value(LED_GPIO);
  if (gpioState == 0) {
    snprintf(outputData, 2, "0\n");
  } else {
    snprintf(outputData, 2, "1\n");
  }

  if (copy_to_user(buffer, outputData, 2)) {
    return -EFAULT;
  }

  return 2;
}

static ssize_t looWrite(struct file *file, const char __user *buffer,
                        size_t size, loff_t *offset) {
  char inputData[2];

  if (copy_from_user(inputData, buffer, size)) {
    return -EFAULT;
  }

  if (inputData[0] == '1') {
    gpio_set_value(LED_GPIO, HIGH);
    printk(KERN_INFO "LED ON\n");
  } else if (inputData[0] == '0') {
    gpio_set_value(LED_GPIO, LOW);
    printk(KERN_INFO "LED OFF\n");
  } else {
    {
      printk(KERN_INFO "Please enter 0 or 1\n");
      return -EINVAL;
    }
  }
  return size;
}

static int __init looInit(void) {
  int ret;
  printk(KERN_INFO "Init Device");

  ret = alloc_chrdev_region(&devNumber, 0, 4, DEV_NAME);
  if (ret < 0) {
    printk(KERN_INFO "Failed to allocate device number");
    goto label_region;
  }

  // GPIO
  ret = gpio_request(LED_GPIO, "LED_Toggle");
  if (ret < 0) {
    printk(KERN_INFO "Failed to request GPIO ");
    goto label_gpio;
  }

  // Create device class
  looClass = class_create(THIS_MODULE, DEV_CLASS);
  if (IS_ERR(looClass)) {
    printk(KERN_INFO "Failed to create device class");
    goto label_class;
  }

  gpio_direction_output(LED_GPIO, LOW);

  // Initialize and add cdev
  cdev_init(&looCdev, &looFops);
  looCdev.owner = THIS_MODULE;
  ret = cdev_add(&looCdev, devNumber, 4);
  if (ret < 0) {
    printk(KERN_INFO "Failed to add cdev");
    goto label_cdev;
  }

  // Create device
  looDevice = device_create(looClass, NULL, devNumber, NULL, DEV_NAME);
  if (IS_ERR(looDevice)) {
    printk(KERN_INFO "Failed to create device");
    goto label_device;
  }

  printk(KERN_INFO "%s: Device created successfully", DEV_NAME);
  return 0;

label_device:
  cdev_del(&looCdev);
label_cdev:
  class_destroy(looClass);
label_class:
  gpio_free(LED_GPIO);
label_gpio:
  unregister_chrdev_region(devNumber, 4);
label_region:
  return ret;
}

static void __exit looExit(void) {
  gpio_set_value(LED_GPIO, LOW);
  device_destroy(looClass, devNumber);
  cdev_del(&looCdev);
  class_destroy(looClass);
  gpio_free(LED_GPIO);
  unregister_chrdev_region(devNumber, 4);
  printk(KERN_INFO "%s: Device removed successfully", DEV_NAME);
}

module_init(looInit);
module_exit(looExit);
