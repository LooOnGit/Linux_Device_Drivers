#include <linux/cdev.h>   //for character device
#include <linux/delay.h>  // msleep function
#include <linux/device.h> //for device and class
#include <linux/fs.h>     //for file operation functions
#include <linux/gpio.h>   //for gpio functions
#include <linux/gpio/consumer.h>
#include <linux/i2c.h>             // I2C functions
#include <linux/init.h>            //for macro __init and __exit
#include <linux/kernel.h>          //for printk
#include <linux/module.h>          //define information module authen, liences
#include <linux/of.h>              // Device Tree API
#include <linux/platform_device.h> // Platform Driver API
#include <linux/slab.h>            // kmalloc function
#include <linux/uaccess.h>         //for copy_to_user and copy_from_user
#define DEV_NAME "LOO_LED"
#define DEV_CLASS "LOO_class"

#define OLED_WIDTH 128
#define OLED_HEIGHT 64
#define OLED_PAGES 8

/* SSD1306 Control bytes */
#define SSD1306_CMD 0x00
#define SSD1306_DATA 0x40

/* SSD1306 Commands */
#define SSD1306_DISPLAY_OFF 0xAE
#define SSD1306_DISPLAY_ON 0xAF
#define SSD1306_SET_CONTRAST 0x81
#define SSD1306_ENTIRE_DISP_ON 0xA4
#define SSD1306_NORM_DISP 0xA6
#define SSD1306_SET_MEM_MODE 0x20
#define SSD1306_SET_COL_ADDR 0x21
#define SSD1306_SET_PAGE_ADDR 0x22

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Loo");
MODULE_DESCRIPTION("A simple LED driver");
MODULE_VERSION("0.1");

static dev_t devNumber;

struct oled_dev {
  struct i2c_client *client;
  struct cdev cdev;
  dev_t devNumber;
  struct class *devClass;
  struct device *dev;
  uint8_t framebuffer[OLED_PAGES][OLED_WIDTH];
};

static const uint8_t font5x7[96][5] = {
    {0x00, 0x00, 0x00, 0x00, 0x00}, /* 0x20 Space */
    {0x00, 0x00, 0x5F, 0x00, 0x00}, /* 0x21 ! */
    {0x00, 0x07, 0x00, 0x07, 0x00}, /* 0x22 " */
    {0x14, 0x7F, 0x14, 0x7F, 0x14}, /* 0x23 # */
    {0x24, 0x2A, 0x7F, 0x2A, 0x12}, /* 0x24 $ */
    {0x23, 0x13, 0x08, 0x64, 0x62}, /* 0x25 % */
    {0x36, 0x49, 0x55, 0x22, 0x50}, /* 0x26 & */
    {0x00, 0x05, 0x03, 0x00, 0x00}, /* 0x27 ' */
    {0x00, 0x1C, 0x22, 0x41, 0x00}, /* 0x28 ( */
    {0x00, 0x41, 0x22, 0x1C, 0x00}, /* 0x29 ) */
    {0x14, 0x08, 0x3E, 0x08, 0x14}, /* 0x2A * */
    {0x08, 0x08, 0x3E, 0x08, 0x08}, /* 0x2B + */
    {0x00, 0x50, 0x30, 0x00, 0x00}, /* 0x2C , */
    {0x08, 0x08, 0x08, 0x08, 0x08}, /* 0x2D - */
    {0x00, 0x60, 0x60, 0x00, 0x00}, /* 0x2E . */
    {0x20, 0x10, 0x08, 0x04, 0x02}, /* 0x2F / */
    {0x3E, 0x51, 0x49, 0x45, 0x3E}, /* 0x30 0 */
    {0x00, 0x42, 0x7F, 0x40, 0x00}, /* 0x31 1 */
    {0x42, 0x61, 0x51, 0x49, 0x46}, /* 0x32 2 */
    {0x21, 0x41, 0x45, 0x4B, 0x31}, /* 0x33 3 */
    {0x18, 0x14, 0x12, 0x7F, 0x10}, /* 0x34 4 */
    {0x27, 0x45, 0x45, 0x45, 0x39}, /* 0x35 5 */
    {0x3C, 0x4A, 0x49, 0x49, 0x30}, /* 0x36 6 */
    {0x01, 0x71, 0x09, 0x05, 0x03}, /* 0x37 7 */
    {0x36, 0x49, 0x49, 0x49, 0x36}, /* 0x38 8 */
    {0x06, 0x49, 0x49, 0x29, 0x1E}, /* 0x39 9 */
    {0x00, 0x36, 0x36, 0x00, 0x00}, /* 0x3A : */
    {0x00, 0x56, 0x36, 0x00, 0x00}, /* 0x3B ; */
    {0x08, 0x14, 0x22, 0x41, 0x00}, /* 0x3C < */
    {0x14, 0x14, 0x14, 0x14, 0x14}, /* 0x3D = */
    {0x00, 0x41, 0x22, 0x14, 0x08}, /* 0x3E > */
    {0x02, 0x01, 0x51, 0x09, 0x06}, /* 0x3F ? */
    {0x32, 0x49, 0x79, 0x41, 0x3E}, /* 0x40 @ */
    {0x7E, 0x11, 0x11, 0x11, 0x7E}, /* 0x41 A */
    {0x7F, 0x49, 0x49, 0x49, 0x36}, /* 0x42 B */
    {0x3E, 0x41, 0x41, 0x41, 0x22}, /* 0x43 C */
    {0x7F, 0x41, 0x41, 0x22, 0x1C}, /* 0x44 D */
    {0x7F, 0x49, 0x49, 0x49, 0x41}, /* 0x45 E */
    {0x7F, 0x09, 0x09, 0x09, 0x01}, /* 0x46 F */
    {0x3E, 0x41, 0x49, 0x49, 0x7A}, /* 0x47 G */
    {0x7F, 0x08, 0x08, 0x08, 0x7F}, /* 0x48 H */
    {0x00, 0x41, 0x7F, 0x41, 0x00}, /* 0x49 I */
    {0x20, 0x40, 0x41, 0x3F, 0x01}, /* 0x4A J */
    {0x7F, 0x08, 0x14, 0x22, 0x41}, /* 0x4B K */
    {0x7F, 0x40, 0x40, 0x40, 0x40}, /* 0x4C L */
    {0x7F, 0x02, 0x0C, 0x02, 0x7F}, /* 0x4D M */
    {0x7F, 0x04, 0x08, 0x10, 0x7F}, /* 0x4E N */
    {0x3E, 0x41, 0x41, 0x41, 0x3E}, /* 0x4F O */
    {0x7F, 0x09, 0x09, 0x09, 0x06}, /* 0x50 P */
    {0x3E, 0x41, 0x51, 0x21, 0x5E}, /* 0x51 Q */
    {0x7F, 0x09, 0x19, 0x29, 0x46}, /* 0x52 R */
    {0x46, 0x49, 0x49, 0x49, 0x31}, /* 0x53 S */
    {0x01, 0x01, 0x7F, 0x01, 0x01}, /* 0x54 T */
    {0x3F, 0x40, 0x40, 0x40, 0x3F}, /* 0x55 U */
    {0x1F, 0x20, 0x40, 0x20, 0x1F}, /* 0x56 V */
    {0x3F, 0x40, 0x38, 0x40, 0x3F}, /* 0x57 W */
    {0x63, 0x14, 0x08, 0x14, 0x63}, /* 0x58 X */
    {0x07, 0x08, 0x70, 0x08, 0x07}, /* 0x59 Y */
    {0x61, 0x51, 0x49, 0x45, 0x43}, /* 0x5A Z */
    {0x00, 0x7F, 0x41, 0x41, 0x00}, /* 0x5B [ */
    {0x02, 0x04, 0x08, 0x10, 0x20}, /* 0x5C \ */
    {0x00, 0x41, 0x41, 0x7F, 0x00}, /* 0x5D ] */
    {0x04, 0x02, 0x01, 0x02, 0x04}, /* 0x5E ^ */
    {0x40, 0x40, 0x40, 0x40, 0x40}, /* 0x5F _ */
    {0x00, 0x01, 0x02, 0x04, 0x00}, /* 0x60 ` */
    {0x20, 0x54, 0x54, 0x54, 0x78}, /* 0x61 a */
    {0x7F, 0x48, 0x44, 0x44, 0x38}, /* 0x62 b */
    {0x38, 0x44, 0x44, 0x44, 0x20}, /* 0x63 c */
    {0x38, 0x44, 0x44, 0x48, 0x7F}, /* 0x64 d */
    {0x38, 0x54, 0x54, 0x54, 0x18}, /* 0x65 e */
    {0x08, 0x7E, 0x09, 0x01, 0x02}, /* 0x66 f */
    {0x0C, 0x52, 0x52, 0x52, 0x3E}, /* 0x67 g */
    {0x7F, 0x08, 0x04, 0x04, 0x78}, /* 0x68 h */
    {0x00, 0x44, 0x7D, 0x40, 0x00}, /* 0x69 i */
    {0x20, 0x40, 0x44, 0x3D, 0x00}, /* 0x6A j */
    {0x7F, 0x10, 0x28, 0x44, 0x00}, /* 0x6B k */
    {0x00, 0x41, 0x7F, 0x40, 0x00}, /* 0x6C l */
    {0x7C, 0x04, 0x18, 0x04, 0x78}, /* 0x6D m */
    {0x7C, 0x08, 0x04, 0x04, 0x78}, /* 0x6E n */
    {0x38, 0x44, 0x44, 0x44, 0x38}, /* 0x6F o */
    {0x7C, 0x14, 0x14, 0x14, 0x08}, /* 0x70 p */
    {0x08, 0x14, 0x14, 0x18, 0x7C}, /* 0x71 q */
    {0x7C, 0x08, 0x04, 0x04, 0x08}, /* 0x72 r */
    {0x48, 0x54, 0x54, 0x54, 0x20}, /* 0x73 s */
    {0x04, 0x3F, 0x44, 0x40, 0x20}, /* 0x74 t */
    {0x3C, 0x40, 0x40, 0x20, 0x7C}, /* 0x75 u */
    {0x1C, 0x20, 0x40, 0x20, 0x1C}, /* 0x76 v */
    {0x3C, 0x40, 0x30, 0x40, 0x3C}, /* 0x77 w */
    {0x44, 0x28, 0x10, 0x28, 0x44}, /* 0x78 x */
    {0x0C, 0x50, 0x50, 0x50, 0x3C}, /* 0x79 y */
    {0x44, 0x64, 0x54, 0x4C, 0x44}, /* 0x7A z */
    {0x00, 0x08, 0x36, 0x41, 0x00}, /* 0x7B { */
    {0x00, 0x00, 0x7F, 0x00, 0x00}, /* 0x7C | */
    {0x00, 0x41, 0x36, 0x08, 0x00}, /* 0x7D } */
    {0x10, 0x08, 0x08, 0x10, 0x08}, /* 0x7E ~ */
};

// File operation function
static int looOpen(struct inode *inode, struct file *filep);
static int looRelease(struct inode *inode, struct file *filep);
static ssize_t looRead(struct file *file, char __user *buffer, size_t size,
                       loff_t *offset);
static ssize_t looWrite(struct file *file, const char __user *buffer,
                        size_t size, loff_t *offset);

// Function I2C
static int ssd1306_write_cmd(struct i2c_client *client, uint8_t cmd) {
  uint8_t buf[2];
  buf[0] = SSD1306_CMD;
  buf[1] = cmd;
  return i2c_master_send(client, buf, 2);
}

static int ssd1306_write_data(struct i2c_client *client, const uint8_t *data,
                              int len) {
  uint8_t *buf;
  int ret;
  buf = kmalloc(len + 1, GFP_KERNEL);
  if (!buf)
    return -ENOMEM;
  buf[0] = SSD1306_DATA;      /* Control byte: 0x40 is data */
  memcpy(buf + 1, data, len); /* copy data in after control byte */
  ret = i2c_master_send(client, buf, len + 1);
  kfree(buf);
  return ret;
}

static int ssd1306_init(struct i2c_client *client) {
  int ret = 0;

  ret |= ssd1306_write_cmd(client, SSD1306_DISPLAY_OFF); /* 0xAE */

  /* Full initialization sequence for SSD1306 128x64 */
  ret |= ssd1306_write_cmd(client, 0xD5); /* Set Display Clock Div */
  ret |= ssd1306_write_cmd(client, 0x80);

  ret |= ssd1306_write_cmd(client, 0xA8); /* Set Multiplex Ratio */
  ret |= ssd1306_write_cmd(client, 0x3F); /* 64-1 for 128x64 */

  ret |= ssd1306_write_cmd(client, 0xD3); /* Set Display Offset */
  ret |= ssd1306_write_cmd(client, 0x00);

  ret |= ssd1306_write_cmd(client, 0x40); /* Set Start Line 0 */

  /* Enable charge pump (Critical for turning on the screen!) */
  ret |= ssd1306_write_cmd(client, 0x8D);
  ret |= ssd1306_write_cmd(client, 0x14);

  ret |= ssd1306_write_cmd(client, SSD1306_SET_MEM_MODE); /* 0x20 */
  ret |= ssd1306_write_cmd(client, 0x02);                 /* Page Addressing */

  ret |= ssd1306_write_cmd(client, 0xA1); /* Segment Remap */
  ret |= ssd1306_write_cmd(client, 0xC8); /* COM Scan Direction */

  ret |= ssd1306_write_cmd(client, 0xDA); /* Set COM Pins Config */
  ret |= ssd1306_write_cmd(client, 0x12);

  ret |= ssd1306_write_cmd(client, SSD1306_SET_CONTRAST); /* 0x81 */
  ret |= ssd1306_write_cmd(client, 0xCF);                 /* 0-255 */

  ret |= ssd1306_write_cmd(client, 0xD9); /* Set Pre-charge Period */
  ret |= ssd1306_write_cmd(client, 0xF1);

  ret |= ssd1306_write_cmd(client, 0xDB); /* Set VCOMH Deselect Level */
  ret |= ssd1306_write_cmd(client, 0x40);

  ret |= ssd1306_write_cmd(client, SSD1306_NORM_DISP);      /* 0xA6 */
  ret |= ssd1306_write_cmd(client, SSD1306_ENTIRE_DISP_ON); /* 0xA4 */

  ret |= ssd1306_write_cmd(client, SSD1306_DISPLAY_ON); /* 0xAF */
  msleep(100);
  return (ret < 0) ? ret : 0;
}

static int ssd1306_clear(struct oled_dev *oled) {
  uint8_t page_buf[OLED_WIDTH]; /* 128 bytes = 1 page */
  int page, ret;
  memset(page_buf, 0x00, OLED_WIDTH); /* 0x00 = all pixel off */
  memset(oled->framebuffer, 0, sizeof(oled->framebuffer));
  for (page = 0; page < OLED_PAGES; page++) {
    ssd1306_write_cmd(oled->client, 0xB0 | page); /* Set page address */
    ssd1306_write_cmd(oled->client, 0x00);        /* Lower col start */
    ssd1306_write_cmd(oled->client, 0x10);        /* Upper col start */
    ret = ssd1306_write_data(oled->client, page_buf, OLED_WIDTH);
    if (ret < 0)
      return ret;
  }
  return 0;
}

static int ssd1306_flush(struct oled_dev *oled) {
  int page;
  for (page = 0; page < OLED_PAGES; page++) {
    ssd1306_write_cmd(oled->client, 0xB0 | page);
    ssd1306_write_cmd(oled->client, 0x00);
    ssd1306_write_cmd(oled->client, 0x10);
    ssd1306_write_data(oled->client, oled->framebuffer[page], OLED_WIDTH);
  }
  return 0;
}

static const uint8_t *get_font(char c) {
  if (c < 0x20 || c > 0x7E)
    c = '?';
  return font5x7[c - 0x20]; /* Dùng mã ASCII để truy cập phần tử mảng */
}

static void oled_draw_char(struct oled_dev *oled, uint8_t col, uint8_t page,
                           char c) {
  const uint8_t *glyph = get_font(c);
  int i;

  if (page >= OLED_PAGES || col + 5 >= OLED_WIDTH)
    return;

  for (i = 0; i < 5; i++) {
    oled->framebuffer[page][col + i] = glyph[i];
  }
  oled->framebuffer[page][col + 5] = 0x00;
}

// File operation structure
static struct file_operations looFops = {.owner = THIS_MODULE,
                                         .open = looOpen,
                                         .release = looRelease,
                                         .read = looRead,
                                         .write = looWrite};

// Called when the device is opened
static int looOpen(struct inode *inode, struct file *filep) {
  struct oled_dev *oled;
  // Extract struct oled_dev based on cdev pointer
  oled = container_of(inode->i_cdev, struct oled_dev, cdev);
  // Save to private_data for looWrite to use later
  filep->private_data = oled;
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
  return 2;
}

static ssize_t looWrite(struct file *file, const char __user *buffer,
                        size_t size, loff_t *offset) {
  struct oled_dev *oled = file->private_data;
  char *kbuf;
  int col = 0, page = 0, i;
  if (size == 0)
    return 0;

  kbuf = kmalloc(size + 1, GFP_KERNEL);
  if (!kbuf)
    return -ENOMEM;

  if (copy_from_user(kbuf, buffer, size)) {
    kfree(kbuf);
    return -EFAULT;
  }
  kbuf[size] = '\0';

  ssd1306_clear(oled);

  for (i = 0; i < size && page < OLED_PAGES; i++) {
    if (kbuf[i] == '\n') {
      page++;
      col = 0;
    } else {
      oled_draw_char(oled, col, page, kbuf[i]);
      col += 6;
      if (col + 6 >= OLED_WIDTH) {
        page++;
        col = 0;
      }
    }
  }

  ssd1306_flush(oled);
  kfree(kbuf);
  return size;
}

static int looLedProbe(struct i2c_client *client,
                       const struct i2c_device_id *id) {
  int ret;
  struct oled_dev *oled;

  printk(KERN_INFO "%s: Probing device at 0x%02X\n", DEV_NAME, client->addr);

  ret = alloc_chrdev_region(&devNumber, 0, 1, DEV_NAME);
  if (ret < 0) {
    printk(KERN_INFO "Failed to allocate device number");
    goto label_region;
  }

  // I2C
  oled = devm_kzalloc(&client->dev, sizeof(*oled), GFP_KERNEL);
  if (!oled)
    return -ENOMEM;

  oled->client = client;
  oled->devNumber = devNumber; /* FIX: Save devNumber so remove can use it */
  i2c_set_clientdata(client, oled);

  // Create device class
  oled->devClass = class_create(THIS_MODULE, DEV_CLASS);
  if (IS_ERR(oled->devClass)) {
    printk(KERN_INFO "Failed to create device class");
    ret = PTR_ERR(oled->devClass);
    goto label_region;
  }

  // Initialize and add cdev
  cdev_init(&oled->cdev, &looFops);
  oled->cdev.owner = THIS_MODULE;
  ret = cdev_add(&oled->cdev, devNumber, 1);
  if (ret < 0) {
    printk(KERN_INFO "Failed to add cdev");
    goto label_cdev;
  }

  // Create device
  oled->dev = device_create(oled->devClass, NULL, devNumber, NULL, DEV_NAME);
  if (IS_ERR(oled->dev)) {
    printk(KERN_INFO "Failed to create device");
    goto label_device;
  }

  ret = ssd1306_init(client);
  if (ret < 0) {
    printk(KERN_ERR "%s: Display init failed!\n", DEV_NAME);
    goto err_display;
  }

  ssd1306_clear(oled);
  printk(KERN_INFO "%s: Ready! /dev/%s created\n", DEV_NAME, DEV_NAME);
  return 0;

err_display:
  device_destroy(oled->devClass, oled->devNumber);
label_device:
  cdev_del(&oled->cdev);
label_cdev:
  class_destroy(oled->devClass);
label_region:
  unregister_chrdev_region(devNumber, 1);
  return ret;
}

static int looLedRemove(struct i2c_client *client) {
  struct oled_dev *oled = i2c_get_clientdata(client);
  ssd1306_clear(oled);
  device_destroy(oled->devClass, oled->devNumber);
  cdev_del(&oled->cdev);
  class_destroy(oled->devClass);
  unregister_chrdev_region(devNumber, 1);

  printk(KERN_INFO "%s: Device removed successfully\n", DEV_NAME);
  return 0;
}

static const struct i2c_device_id oled_id[] = {
    {"ssd1306", 0}, {} /* NULL terminator */
};
MODULE_DEVICE_TABLE(i2c, oled_id);

static const struct of_device_id oled_of_match[] = {
    {.compatible = "loo,ssd1306"}, {}};
MODULE_DEVICE_TABLE(of, oled_of_match);

static struct i2c_driver oled_i2c_driver = {
    .probe = looLedProbe,
    .remove = looLedRemove,
    .id_table = oled_id,
    .driver =
        {
            .name = DEV_NAME,
            .of_match_table = oled_of_match,
            .owner = THIS_MODULE,
        },
};
module_i2c_driver(oled_i2c_driver);
