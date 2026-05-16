#include <linux/module.h>
#include <linux/kernel.h> //for printk
#include <linux/init.h> //for macro __init and __exit

static int __init helloInit(void)
{
    printk(KERN_INFO "Hello World\n");
    return 0;
}

static void __exit helloExit(void)
{
    printk(KERN_INFO "Goodbye\n");
}

module_init(helloInit);
module_exit(helloExit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Loo");
MODULE_DESCRIPTION("A simple hello world kernel module");