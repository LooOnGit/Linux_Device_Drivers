#include <linux/module.h> // for module macros
#include <linux/init.h> // for init and exit macros
#include <linux/fs.h> // for file operations
#include <linux/cdev.h> // for cdev macros
#include <linux/device.h>

static unsigned int major; //major number for device
static dev_t myDevt = 0;
static struct cdev myCdev;
static struct class *myClass;

/*=======================File Operation==========================*/
static int myOpen(struct inode *inode, struct file *filp)
{
    pr_info("My Device is opened!\n");
    return 0;
}

static int myRelease(struct inode *inode, struct file *filp)
{
    pr_info("My Device is released!\n");
    return 0;
}

static ssize_t myRead(struct file *filp, char __user *buf, size_t count, loff_t *pos)
{
    pr_info("My Device is read!\n");
    return 0;
}

static ssize_t myWrite(struct file *filp, const char __user *buf, size_t count, loff_t *offset)
{
    pr_info("My Device is written!\n");
    return count;
}

static struct file_operations myFops = 
{
    .owner = THIS_MODULE,
    .open = myOpen,
    .release = myRelease,
    .read = myRead,
    .write = myWrite
};


/*======================Call when insmod========================*/
static int __init driverInit(void)
{
    struct device *myDevice;
    int error; 

     /* Get a range of minor numbers (starting with 0) to work with */
    error = alloc_chrdev_region(&myDevt, 0, 10, "my_device");
    if(error < 0)
    {
        pr_err("Can't get major number\n");
        goto err_alloc;
    }

    major = MAJOR(myDevt);
    pr_info("Major is %d\n", major);
    pr_info("Device number %d and %d\n", MINOR(myDevt), MINOR(myDevt + 1));

    /* Create device class, visible in /sys/class */
    myClass = class_create(THIS_MODULE, "my_device");
    if(IS_ERR(myClass))
    {
        pr_err("Can't create device class\n");
        error = PTR_ERR(myClass);
        goto err_class;
    }

    /* Initialize the char device and tie a file_operations to it */
    cdev_init(&myCdev, &myFops);

    /* Add the char device to the system */
    error = cdev_add(&myCdev, myDevt, 10);
    if(error < 0)
    {
        pr_err("Can't add char device\n");
        goto err_cdev;
    }

    /* Create device file in /dev */
    myDevice = device_create(myClass,
                    NULL,          /* no parent device */
                    myDevt,        /* associated dev_t */
                    NULL,          /* no additional data */
                    "my_device");  /* device name */
    if(IS_ERR(myDevice))
    {
        pr_err("Can't create device file\n");
        error = PTR_ERR(myDevice);
        goto err_device;
    }

    pr_info("Device file created at /dev/my_device\n");
    return 0;

err_device:
    cdev_del(&myCdev);
err_cdev:
    class_destroy(myClass);
err_class:
    unregister_chrdev_region(myDevt, 10);
err_alloc:
    return error;
}


/*======================Call when rmmod=========================*/
static void __exit driverExit(void)
{
    device_destroy(myClass, myDevt);
    cdev_del(&myCdev);
    class_destroy(myClass);
    unregister_chrdev_region(myDevt, 10);
    pr_info("Major number %d is unregistered\n", major);
}


module_init(driverInit);
module_exit(driverExit);
MODULE_LICENSE("GPL"); //License Kernel
