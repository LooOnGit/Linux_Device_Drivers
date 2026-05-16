#include <linux/module.h>
#include <linux/kernel.h> //for printk
#include <linux/init.h> //for macro __init and __exit
#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/device.h>
#include <linux/cdev.h>

#define DEV_NAME "LooSensor"
#define CLASS_NAME "LooClass"

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Loo");
MODULE_DESCRIPTION("A Virtual Sensor Driver");
MODULE_VERSION("0.1");

static dev_t devNumber;
static struct class* looClass;
static struct device* looDevice;
static struct cdev looCdev;

static int temperatureCesius = 25;
static bool temperatureEnable = false;
static char data[16];

// File operation function prototypes
static int looOpen(struct inode *inodep, struct file *filep);
static int looRelease(struct inode *inodep, struct file *filep);
static ssize_t looRead(struct file *filep, char __user *buffer, size_t size, loff_t *offset);
static ssize_t looWrite(struct file *filep, const char __user *buffer, size_t size, loff_t *offset);

//File operation structure
static struct file_operations looFops = {
    .owner = THIS_MODULE,
    .open = looOpen,
    .release = looRelease,
    .read = looRead,
    .write = looWrite
};

//Called when the device is opened
static int looOpen(struct inode *inodep, struct file *filep)
{
    printk(KERN_INFO "%s: Device opened\n", DEV_NAME);
    return 0;
}

//Called when the device is closed
static int looRelease(struct inode *inodep, struct file *filep)
{
    printk(KERN_INFO "%s: Device closed\n", DEV_NAME);
    return 0;
}

//Called when the device is closed
static int looRead(struct file *filep, char __user *buffer, size_t size, loff_t *offset)
{
    int temp = temperatureCesius;
    int tempLen;

    //Convert to Fahrenheit if needed
    if(temperatureEnable == true)
    {
        tempLen =  snprintf(data, sizeof(data), "%d C\n", temp);
    }else
    {
        tempLen =  snprintf(data, sizeof(data), "%d C\n", 0);
    }


    //Only send data once per head
    if(*offset >= tempLen)
    {
        return 0;
    }

    //Copy data to user space
    if(copy_to_user(buffer, data, tempLen))
    {
        return -EFAULT;
    }

    *offset += tempLen;
    return tempLen;
}

//Called when device is written to
static ssize_t looWrite(struct file *filep, const char __user *buffer, size_t size, loff_t *offset)
{
    char enableChar;

    //Copy only the first byte to from user space
    if(copy_from_user(&enableChar, buffer, 1))
    {
        return -EFAULT;
    }

    //Set temperature mode
    if(enableChar == 'F')
    {
        printk(KERN_INFO "%s: Set temperature mode to Fahrenheit\n", DEV_NAME);
        temperatureEnable = false;
    }else
    {
        printk(KERN_INFO "%s: Set temperature mode to Celsius\n", DEV_NAME);
        temperatureEnable = true;
    }
    return size;
}

//Module initialization
static int __init looInit(void)
{
    int ret;

    //Module initialization
    ret = alloc_chrdev_region(&devNumber, 0, 4, DEV_NAME);
    if(ret < 0)
    {
        printk(KERN_ERR "Failed to allocate device number\n");
        return ret;
    }
    
    //Create device class
    looClass = class_create(THIS_MODULE, CLASS_NAME);
    if(IS_ERR(looClass))
    {
        unregister_chrdev_region(devNumber, 4);
        printk(KERN_ERR "Failed to create device class");
        return PTR_ERR(looClass);
    }
    
    //Initialize and add cdev
    cdev_init(&looCdev, &looFops);
    looCdev.owner = THIS_MODULE;
    ret = cdev_add(&looCdev, devNumber, 4);
    if(ret<0)
    {
        printk(KERN_ERR "Failed to add cdev\n");
        unregister_chrdev_region(devNumber,4);
        class_destroy(looClass);
        return ret;  
    }

    //Create device
    looDevice = device_create(looClass, NULL, devNumber, NULL, DEV_NAME);
    if(IS_ERR(looDevice))
    {
        class_destroy(looClass);
        cdev_del(&looCdev);
        unregister_chrdev_region(devNumber, 4);
        printk(KERN_ERR "Failed to create device");
        return PTR_ERR(looDevice);
    }

    printk(KERN_INFO "%s: Device created successfully", DEV_NAME);
    return 0;
}

//Module cleanup function
static void __exit looExit(void)
{
    device_destroy(looClass, devNumber);
    class_destroy(looClass);
    cdev_del(&looCdev);
    unregister_chrdev_region(devNumber, 4);
    printk(KERN_INFO "%s: Device removed successfully", DEV_NAME);
}

module_init(looInit);
module_exit(looExit);



