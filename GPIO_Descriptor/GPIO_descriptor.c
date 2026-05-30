#include <linux/cdev.h>   //for character device
#include <linux/device.h> //for device and class
#include <linux/fs.h>     //for file operation functions
#include <linux/gpio.h>   //for gpio functions
#include <linux/gpio/consumer.h>
#include <linux/init.h>            //for macro __init and __exit
#include <linux/kernel.h>          //for printk
#include <linux/module.h>          //define information module authen, liences
#include <linux/of.h>              // Device Tree API
#include <linux/platform_device.h> // Platform Driver API
#include <linux/uaccess.h>         //for copy_to_user and copy_from_user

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
static struct gpio_desc *led_desc;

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
  gpioState = gpiod_get_value(led_desc);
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
    gpiod_set_value(led_desc, HIGH);
    printk(KERN_INFO "LED ON\n");
  } else if (inputData[0] == '0') {
    gpiod_set_value(led_desc, LOW);
    printk(KERN_INFO "LED OFF\n");
  } else {
    {
      printk(KERN_INFO "Please enter 0 or 1\n");
      return -EINVAL;
    }
  }
  return size;
}

static int looLedProbe(struct platform_device *pdev) {
  int ret;
  printk(KERN_INFO "Init Device");

  ret = alloc_chrdev_region(&devNumber, 0, 1, DEV_NAME);
  if (ret < 0) {
    printk(KERN_INFO "Failed to allocate device number");
    goto label_region;
  }

  // GPIO
  led_desc = devm_gpiod_get(&pdev->dev, "myled", GPIOD_OUT_LOW);
  if (IS_ERR(led_desc)) {
    printk(KERN_ERR "Failed to get led gpio");
    ret = PTR_ERR(led_desc);
    goto label_region;
  }

  // Create device class
  looClass = class_create(THIS_MODULE, DEV_CLASS);
  if (IS_ERR(looClass)) {
    printk(KERN_INFO "Failed to create device class");
    ret = PTR_ERR(looClass);
    goto label_region;
  }

  // Initialize and add cdev
  cdev_init(&looCdev, &looFops);
  looCdev.owner = THIS_MODULE;
  ret = cdev_add(&looCdev, devNumber, 1);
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
label_region:
  unregister_chrdev_region(devNumber, 1);
  return ret;
}

static int looLedRemove(struct platform_device *pdev) {
  gpiod_set_value(led_desc, 0);
  device_destroy(looClass, devNumber);
  cdev_del(&looCdev);
  class_destroy(looClass);
  unregister_chrdev_region(devNumber, 1);

  printk(KERN_INFO "%s: Device removed successfully\n", DEV_NAME);
  return 0;
}

static const struct of_device_id loo_led_of_match[] = {
    {
        .compatible = "loo,my-custom-driver",
    },
    {}};
MODULE_DEVICE_TABLE(of, loo_led_of_match);

static struct platform_driver looLedDriver = {
    .probe = looLedProbe,
    .remove = looLedRemove,
    .driver = {.name = DEV_NAME, .of_match_table = loo_led_of_match}};

module_platform_driver(looLedDriver);
