#include <linux/module.h> // for module macros
#include <linux/init.h> // for init and exit macros
#include <linux/fs.h> // for file operations
// #include <linux/version.h> // for version macros
// #include <linux/device.h> // for device macros
// #include <linux/cdev.h> // for cdev macros

static unsigned int major; //major number for device
static dev_t myDevt = 0;

/*======================Call when insmod========================*/
static int __init driverInit(void)
{
    int error; 

    error = alloc_chrdev_region(&myDevt, 0, 10, "my_device");
    if(error < 0)
    {
        pr_err("Can't get major number\n");
        return error;
    }

    major = MAJOR(myDevt);
    pr_info("Major is %d\n", major);

    pr_info("Device number %d and %d\n", MINOR(myDevt), MINOR(myDevt + 1));

    return 0;
}


/*======================Call when rmmod=========================*/
static void __exit driverExit(void)
{
}


module_init(driverInit);
module_exit(driverExit);
MODULE_LICENSE("GPL"); //Linecense Kernel
