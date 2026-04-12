#include <linux/module.h>/*Needed by all modules*/
#include <linux/init.h> /*Needed for the macros*/
#include <linux/kernel.h> /*Needed for KERN_INFO*/
#include <linux/io.h>    /*Needed for ioremap, readl_relaxed, writel_relaxed*/
#include <linux/delay.h> /*Needed for msleep*/
#include <linux/timer.h>
#include <linux/jiffies.h>


#define GPIO_ADDR_BASE 0x44E07000
#define ADDR_SIZE (0x1000)
#define GPIO_SETDATAOUT_OFFSET 0x194
#define GPIO_CLEARDATAOUT_OFFSET 0x190
#define GPIO_OE_OFFSET 0x134
#define LED ~(1<<31)
#define DATA_OUT (1 << 31)

void __iomem *gpio_base;

struct timer_list my_timer;
static int  blink_counter = 0;
static bool led_state     = false;


static void timer_function(struct timer_list *timer)
{
    if (blink_counter >= 20)
        return;

    if (led_state)
        writel_relaxed(DATA_OUT, gpio_base + GPIO_CLEARDATAOUT_OFFSET);
    else
        writel_relaxed(DATA_OUT, gpio_base + GPIO_SETDATAOUT_OFFSET);

    led_state = !led_state;
    blink_counter++;

    mod_timer(&my_timer, jiffies + msecs_to_jiffies(500));
}



static void blink(void)
{
    int i;
    for(i = 10; i > 0; i--)
    {
        writel_relaxed(DATA_OUT, gpio_base + GPIO_SETDATAOUT_OFFSET);
        msleep(500);
        writel_relaxed(DATA_OUT, gpio_base + GPIO_CLEARDATAOUT_OFFSET);
        msleep(500);
    }
}

static int __init gpio_led_init(void)
{
    u32 reg_data;
    pr_info("Loading hello module ...\n");
    pr_info("Hello world\n");

    gpio_base = ioremap(GPIO_ADDR_BASE, ADDR_SIZE); /*Map the physical address to virtual address*/
    if (!gpio_base) {
        pr_err("Failed to ioremap\n");
        return -ENOMEM;
    }
    
    reg_data = readl_relaxed(gpio_base + GPIO_OE_OFFSET);
    reg_data &= LED;
    writel_relaxed(reg_data, gpio_base + GPIO_OE_OFFSET);

    // blink();
    timer_setup(&my_timer, timer_function, 0);
    add_timer(&my_timer);

    return 0;
}

static void __exit gpio_led_exit(void)
{
    del_timer_sync(&my_timer);
    if (gpio_base)
        iounmap(gpio_base);

    pr_info("Unloading hello module ...\n");
    pr_info("Goodbye world\n");
}

module_init(gpio_led_init);
module_exit(gpio_led_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("LooOnLinux");
MODULE_DESCRIPTION("A simple GPIO LED driver");
MODULE_VERSION("0.1");


