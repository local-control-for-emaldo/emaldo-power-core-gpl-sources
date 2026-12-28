/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * mcu_driver - device structures and interfaces for the MCU driver
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 */
#ifndef __MCU_DRIVER_H__
#define __MCU_DRIVER_H__

#include <linux/module.h>
#include <linux/sysrq.h>
#include <linux/platform_device.h>
#include <linux/serial_core.h>
#include <linux/clk.h>
#include <linux/delay.h>
#include <linux/rational.h>
#include <linux/of_device.h>
#include <linux/poll.h>
#include <linux/platform_data/dma-imx.h>
#include <linux/kfifo.h>

#include <linux/fs.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/init.h>
#include <linux/uaccess.h>
#include <linux/slab.h>
#include <linux/delay.h>
#include <linux/signal.h>
#include <linux/sched/signal.h>
#include <linux/device.h>
#include <linux/gpio.h> 
#include <linux/of_gpio.h>
/* I/O control by each command. */
#define MCU_IOC_MAGIC '\x74'

#define MCU_SET_UPDATA_MODE		(_IOW(MCU_IOC_MAGIC,  0, int))

/* i.MX21 type uart runs on all i.mx except i.MX1 and i.MX6q */
enum imx_uart_type {
	IMX1_UART,
	IMX21_UART,
	IMX53_UART,
	IMX6Q_UART,
};

/* device type dependent stuff */
struct imx_uart_data {
	unsigned uts_reg;
	enum imx_uart_type devtype;
};

struct imx_port {
	dev_t devt; // device number
	//struct uart_port	port;
	struct timer_list	timer;
	struct timer_list	keep_live_timer;
	//unsigned int		old_status;
	struct clk		*clk_ipg;
	struct clk		*clk_per;
	const struct imx_uart_data *devdata;

	//struct mctrl_gpios *gpios;

	/* shadow registers */
	unsigned int ucr1;
	unsigned int ucr2;
	unsigned int ucr3;
	unsigned int ucr4;
	unsigned int ufcr;

	//struct pm_qos_request   pm_qos_req;

	struct	circ_buf	Rx_circ_buf;	/* RX ring buffer */
	struct	circ_buf	Tx_circ_buf;	/* TX ring buffer */
	#define UART_CIRC_LENGTH 			512
	unsigned int		uartclk;		/* base uart clock */
	unsigned int        baud;
	#define UART_BAUND 					115200
	unsigned int		fifosize;		/* tx fifo size */
	unsigned int		timeout;		/* character-based timeout */
	spinlock_t		lock;
	unsigned int		line;			/* port index */
	//unsigned long		iobase;			/* in/out[bwl] */
	unsigned char __iomem	*membase;		/* read/write[bwl] */
	resource_size_t		mapbase;		/* for ioremap */
	//resource_size_t		mapsize;
	struct device		*dev;			/* parent device */

	struct workqueue_struct * workqueue;
	struct work_struct rx_work;
	struct work_struct rst_work;
	wait_queue_head_t waitqueue;
	struct kfifo rx_fifo;
	unsigned int rx_buflen;
	#define RX_FIFO_SIZE 256
	struct mutex buf_lock;
	struct list_head device_entry;
	#define USERS_MAX 20
	uint8_t users;
	pid_t user_pid[USERS_MAX];
    char ev_red_status;
    char ev_green_status;
	char inverter_1_status;
	char inverter_2_status;
	char inverter_3_status;
	char con_power_status;
    char network_4g_power_status;
    int16_t temperature;
	char version_str[9]; 
	char mcu_mode_str[24];
	#define INVERTER_FACTORY_STR_MAX 24
	char inverter_factory_str[INVERTER_FACTORY_STR_MAX]; 
	char hardware_version;
	char updata_mode;
	unsigned char mcu_batt_per;// backup battery percentage
	unsigned char mcu_batt_charge_status;// backup battery charging state
	unsigned char mcu_batt_dc_input;// backup battery DC input present
	unsigned char mcu_pwr_status;// MCU supply control state

	int reset_gpio; // MCU reset GPIO
	unsigned long last_receive_time; // timestamp of the last received byte
};


/**
 * struct mcu_driver: Host side mcu driver
 * @name:		Name of the driver to use with this device
 * @major:		Driver's major number
 * @minor_start:	Driver's minor number starts from
 * @num:		The max number of the devices which use this driver
 * @mcu_cdev:		The handle lets the devices act as character devices
 * @mcu_class:		The class for being registed into file system
 * @owner:		This driver owned by which kernel module
 */
struct mcu_driver {
	char *name;
	int major;
	int minor_start;
	int num;
	struct cdev mcu_cdev;
	struct class *mcu_class;
	struct module *owner;
};


/*
 * This determines how often we check the modem status signals
 * for any change.  They generally aren't connected to an IRQ
 * so we have to poll them.  We also check immediately before
 * filling the TX fifo incase CTS has been dropped.
 */
#define MCTRL_TIMEOUT	(250*HZ/1000)

#define UART_NR 8
#define IMX_MODULE_MAX_CLK_RATE	80000000


#define __DRIVER_NAME		"mcu"
#ifndef N_MCU_MINORS
#define N_MCU_MINORS	8
#endif

extern struct imx_port *imx_uart_ports[UART_NR];
extern unsigned char current_port;


#define uart_circ_empty(circ)		((circ)->head == (circ)->tail)
#define uart_circ_full(circ)		((circ)->head == (circ)->tail + 1)

int uart_send(char *buf,int length);
void send_signal_to_user(void);
void mcu_rst(void);
//#define TEST_DRIVER 

#ifdef TEST_DRIVER
#define MCU_RESET_LEVEL 0 // MCU reset level
#else
#define MCU_RESET_LEVEL 1 // MCU reset level
#endif
#endif //__MCU_DRIVER_H__
