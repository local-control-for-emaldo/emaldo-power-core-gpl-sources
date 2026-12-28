/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * mcu_driver - character device driver for the on-board MCU over i.MX UART
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 */
#include "mcu_drv.h"
#include "din.h"
#include "imx_uart.h"
#include <linux/sched.h>


struct mcu_driver mcu_drv = {
	.name = __DRIVER_NAME,
	.num = N_MCU_MINORS,
	.owner = THIS_MODULE,
};

static DECLARE_BITMAP(minors, N_MCU_MINORS);
static DEFINE_MUTEX(minors_lock);


struct imx_port *imx_uart_ports[UART_NR];
unsigned char current_port = 0;

static LIST_HEAD(device_list);
static DEFINE_MUTEX(device_list_lock);
static char data_buf[1024] = {0};

/**
 * @brief send SIGPWR to the processes holding the device
 */
void send_signal_to_user(void)
{
	#if 0
	struct pid *pid_struct;
	struct task_struct *task;
	
	pid_t pid = task_pid_nr(current);  
  
    // print PID  
    printk(KERN_INFO "Device opened by process with PID: %d\n", pid);


	pid_struct = get_pid(task_pid(current));
	if (pid_struct) {
		int client_pid = pid_nr(pid_struct);
		printk(KERN_INFO "Process PID: %d\n", client_pid);

		// Send signal to the client process
		task = pid_task(find_vpid(client_pid), PIDTYPE_PID);
		if (task) {
			send_sig(SIGPWR, task, 0);
			printk(KERN_INFO "Signal sent to PID: %d\n", client_pid);
		} else {
			printk(KERN_INFO "Failed to send signal to PID: %d\n", client_pid);
		}

		put_pid(pid_struct);
	}
	#else
	struct imx_port *sport = imx_uart_ports[current_port];
	struct task_struct *task;
	int i = 0;
	for(i = 0;i <sport->users;i++ ){
		task = pid_task(find_vpid(sport->user_pid[i]), PIDTYPE_PID);
		if (task) {
			send_sig(SIGPWR, task, 0);
			printk(KERN_INFO "Signal sent to PID: %d\n", sport->user_pid[i]);
		} else {
			printk(KERN_INFO "Failed to send signal to PID: %d\n", sport->user_pid[i]);
		}
	}
	
	#endif
}

/**
 * @brief reset the MCU in hardware
 */
void mcu_rst(void)
{
	struct imx_port *sport = imx_uart_ports[current_port];
	
	gpio_set_value(sport->reset_gpio,MCU_RESET_LEVEL);
	usleep_range(100000, 500000);
	gpio_set_value(sport->reset_gpio,!MCU_RESET_LEVEL);
	
}

/**
 * @brief reset work callback
 * @param  work             My Param doc
 */
static void rst_work(struct work_struct *work)
{
	struct imx_port *sport = imx_uart_ports[current_port];
	unsigned long now = jiffies;
	if (time_after(now, sport->last_receive_time + 5 * HZ)) {
		sport->last_receive_time = jiffies;
		// gpio_set_value(sport->reset_gpio,MCU_RESET_LEVEL);
		// usleep_range(100000, 500000);
		// gpio_set_value(sport->reset_gpio,!MCU_RESET_LEVEL);
		mcu_rst();
		printk("rst_work\n");
	}
}

/**
 * @brief write callback for the mcu_rst attribute
 * @param  dev              My Param doc
 * @param  attr             My Param doc
 * @param  buf              My Param doc
 * @param  len              My Param doc
 * @return ssize_t 
 */
static ssize_t set_mcu_rst(struct device *dev,
                 struct device_attribute *attr,
                 const char *buf, size_t len)        // called on echo/write from user space
{
	
	if(buf[0] == '1')
	{
		mcu_rst();
	}
	else
	{
		printk("err updata mode param,only set 1\n");
		return len;
	}
	
    return len;
}


static DEVICE_ATTR(mcu_rst, S_IWUSR, NULL, set_mcu_rst);

/**
 * @brief read callback for the updata_mode attribute
 * @param  dev              My Param doc
 * @param  attr             My Param doc
 * @param  buf              My Param doc
 * @return ssize_t number of bytes written
 */
static ssize_t show_updata_mode(struct device *dev,
                  struct device_attribute *attr, char *buf)        // called on read/cat from user space
{
	struct imx_port *sport = imx_uart_ports[current_port];
	
    return sprintf(buf, "%d\n", sport->updata_mode);
}

/**
 * @brief write callback for the updata_mode attribute
 * @param  dev              My Param doc
 * @param  attr             My Param doc
 * @param  buf              My Param doc
 * @param  len              My Param doc
 * @return ssize_t 
 */
static ssize_t set_updata_mode(struct device *dev,
                 struct device_attribute *attr,
                 const char *buf, size_t len)        // called on echo/write from user space
{
	struct imx_port *sport = imx_uart_ports[current_port];
	if(sport ->users<= 0)
	{
		printk("no user open driver\n");
		return len;
	}
	// if(buf[0] == '0')
	// {
	// 	sport->updata_mode = 0;
	// }
	// else if(buf[0] == '1')
	if(buf[0] == '1')
	{
		sport->updata_mode = 1;
		Din_updata_mode();
			}
	else
	{
		sport->updata_mode = 0;
		return len;
	}
	
    return len;
}


static DEVICE_ATTR(updata_mode, S_IWUSR|S_IRUSR, show_updata_mode, set_updata_mode);


/**
 * @brief read callback for the mcu_status attribute
 * @param  dev              My Param doc
 * @param  attr             My Param doc
 * @param  buf              My Param doc
 * @return ssize_t number of bytes written
 */
static ssize_t show_mcu_status(struct device *dev,
                  struct device_attribute *attr, char *buf)        // called on read/cat from user space
{
	struct imx_port *sport = imx_uart_ports[current_port];
	if(sport ->users > 0)
	{
		Din_get_status();
		usleep_range(100000, 100500);
	}
	
	// if(sport->mcu_batt_per == 0xff)
	// {
	// 	return sprintf(buf, "batt : charging power: %d\n",sport->mcu_pwr_status);
	// }
	// else
	// {
	// 	return sprintf(buf, "batt : %%%d power: %d\n", sport->mcu_batt_per,sport->mcu_pwr_status);
	// }
    return sprintf(buf, "%d %d %d\n", sport->mcu_batt_charge_status,sport->mcu_batt_dc_input,sport->mcu_pwr_status);
}

/**
 * @brief write callback for the mcu_status attribute
 * @param  dev              My Param doc
 * @param  attr             My Param doc
 * @param  buf              My Param doc
 * @param  len              My Param doc
 * @return ssize_t 
 */
static ssize_t set_mcu_status(struct device *dev,
                 struct device_attribute *attr,
                 const char *buf, size_t len)        // called on echo/write from user space
{
	char power_off_str[] = "power_off";
	struct imx_port *sport = imx_uart_ports[current_port];
	if(sport ->users<= 0)
	{
		printk("no user open driver\n");
		return len;
	}
	
	if(strncmp(buf,power_off_str,strlen(power_off_str)-1) == 0)
	{
		Din_poweroff();
	}
    return len;
}


static DEVICE_ATTR(mcu_status, S_IWUSR|S_IRUSR, show_mcu_status, set_mcu_status);





/**
 * @brief read callback for the mcu_version attribute
 * @param  dev              My Param doc
 * @param  attr             My Param doc
 * @param  buf              My Param doc
 * @return ssize_t number of bytes written
 */
static ssize_t show_mcu_version(struct device *dev,
                  struct device_attribute *attr, char *buf)        // called on read/cat from user space
{
	struct imx_port *sport = imx_uart_ports[current_port];
	if(sport ->users > 0)
	{
		Din_get_version();
		usleep_range(100000, 100500);
	}
    return sprintf(buf, "%s\n", sport->version_str);
}

static DEVICE_ATTR(mcu_version, S_IRUSR, show_mcu_version, NULL);


/**
 * @brief read callback for the hardware_version attribute
 * @param  dev              My Param doc
 * @param  attr             My Param doc
 * @param  buf              My Param doc
 * @return ssize_t number of bytes written
 */
static ssize_t show_hardware_version(struct device *dev,
                  struct device_attribute *attr, char *buf)        // called on read/cat from user space
{
	struct imx_port *sport = imx_uart_ports[current_port];
	if(sport ->users > 0)
	{
		Din_get_version();
		usleep_range(100000, 100500);
	}
    return sprintf(buf, "%d\n", sport->hardware_version);
}

static DEVICE_ATTR(hardware_version, S_IRUSR, show_hardware_version, NULL);

/**
 * @brief read callback for the inverter_factory attribute
 * @param  dev              My Param doc
 * @param  attr             My Param doc
 * @param  buf              My Param doc
 * @return ssize_t number of bytes written
 */
static ssize_t show_inverter_factory(struct device *dev,
                  struct device_attribute *attr, char *buf)        // called on read/cat from user space
{
	struct imx_port *sport = imx_uart_ports[current_port];
	if(sport ->users > 0)
	{
		Din_get_version();
		usleep_range(100000, 100500);
	}
    return sprintf(buf, "%s\n", sport->inverter_factory_str);
}

static DEVICE_ATTR(inverter_factory, S_IRUSR, show_inverter_factory, NULL);


/**
 * @brief read callback for the mcu_mode attribute
 * @param  dev              My Param doc
 * @param  attr             My Param doc
 * @param  buf              My Param doc
 * @return ssize_t number of bytes written
 */
static ssize_t show_mcu_mode(struct device *dev,
                  struct device_attribute *attr, char *buf)        // called on read/cat from user space
{
	struct imx_port *sport = imx_uart_ports[current_port];
	if(sport ->users > 0)
	{
		Din_get_mcu_mode();
		usleep_range(100000, 100500);
	}
    return sprintf(buf, "%s\n", sport->mcu_mode_str);
}

static DEVICE_ATTR(mcu_mode, S_IRUSR, show_mcu_mode, NULL);

/**
 * @brief read callback for the ev_red attribute
 * @param  dev              My Param doc
 * @param  attr             My Param doc
 * @param  buf              My Param doc
 * @return ssize_t number of bytes written
 */
static ssize_t show_ev_red(struct device *dev,
                  struct device_attribute *attr, char *buf)        // called on read/cat from user space
{
	struct imx_port *sport = imx_uart_ports[current_port];
	if(sport ->users > 0)
	{
		Din_get_IO_status(MCU_EV_RED_IO);
		usleep_range(100000, 100500);
	}
    return sprintf(buf, "%d\n", sport->ev_red_status);
}

/**
 * @brief write callback for the ev_red attribute
 * @param  dev              My Param doc
 * @param  attr             My Param doc
 * @param  buf              My Param doc
 * @param  len              My Param doc
 * @return ssize_t 
 */
static ssize_t set_ev_red(struct device *dev,
                 struct device_attribute *attr,
                 const char *buf, size_t len)        // called on echo/write from user space
{
	struct imx_port *sport = imx_uart_ports[current_port];
	if(sport ->users<= 0)
	{
		printk("no user open driver\n");
		return len;
	}
	if(buf[0] == '0')
	{
		sport->ev_red_status = 0;
	}
	else if(buf[0] == '1')
	{
		sport->ev_red_status = 1;
	}
	else
	{
		printk("err IO input");
		return len;
	}
	Din_set_io(MCU_EV_RED_IO,(!!sport->ev_red_status));
    return len;
}
static DEVICE_ATTR(ev_red, S_IWUSR|S_IRUSR, show_ev_red, set_ev_red);

/**
 * @brief read callback for the ev_green attribute
 * @param  dev              My Param doc
 * @param  attr             My Param doc
 * @param  buf              My Param doc
 * @return ssize_t number of bytes written
 */
static ssize_t show_ev_green(struct device *dev,
                  struct device_attribute *attr, char *buf)        // called on read/cat from user space
{
	struct imx_port *sport = imx_uart_ports[current_port];
	if(sport ->users > 0)
	{
		Din_get_IO_status(MCU_EV_GREEN_IO);
		usleep_range(100000, 100500);
	}
    return sprintf(buf, "%d\n", sport->ev_green_status);
}

/**
 * @brief write callback for the ev_green attribute
 * @param  dev              My Param doc
 * @param  attr             My Param doc
 * @param  buf              My Param doc
 * @param  len              My Param doc
 * @return ssize_t 
 */
static ssize_t set_ev_green(struct device *dev,
                 struct device_attribute *attr,
                 const char *buf, size_t len)        // called on echo/write from user space
{
	struct imx_port *sport = imx_uart_ports[current_port];
	if(sport ->users<= 0)
	{
		printk("no user open driver\n");
		return len;
	}
	if(buf[0] == '0')
	{
		sport->ev_green_status = 0;
	}
	else if(buf[0] == '1')
	{
		sport->ev_green_status = 1;
	}
	else
	{
		printk("err IO input");
		return len;
	}
	Din_set_io(MCU_EV_GREEN_IO,(!!sport->ev_green_status));
    return len;
}
static DEVICE_ATTR(ev_green, S_IWUSR|S_IRUSR, show_ev_green, set_ev_green);



/**
 * @brief read callback for the inverter_0 attribute
 * @param  dev              My Param doc
 * @param  attr             My Param doc
 * @param  buf              My Param doc
 * @return ssize_t number of bytes written
 */
static ssize_t show_inverter_1(struct device *dev,
                  struct device_attribute *attr, char *buf)        // called on read/cat from user space
{
	struct imx_port *sport = imx_uart_ports[current_port];
	if(sport ->users > 0)
	{
		Din_get_IO_status(MCU_INVERTER_1_IO);
		usleep_range(100000, 100500);
	}
	
    return sprintf(buf, "%d\n", sport->inverter_1_status);
}

/**
 * @brief write callback for the inverter_0 attribute
 * @param  dev              My Param doc
 * @param  attr             My Param doc
 * @param  buf              My Param doc
 * @param  len              My Param doc
 * @return ssize_t 
 */
static ssize_t set_inverter_1(struct device *dev,
                 struct device_attribute *attr,
                 const char *buf, size_t len)        // called on echo/write from user space
{
	struct imx_port *sport = imx_uart_ports[current_port];
	if(sport ->users<= 0)
	{
		printk("no user open driver\n");
		return len;
	}
	if(buf[0] == '0')
	{
		sport->inverter_1_status = 0;
	}
	else if(buf[0] == '1')
	{
		sport->inverter_1_status = 1;
	}
	else
	{
		printk("err IO input");
		return len;
	}
	Din_set_io(MCU_INVERTER_1_IO,(!!sport->inverter_1_status));
    return len;
}
static DEVICE_ATTR(inverter_0, S_IWUSR|S_IRUSR, show_inverter_1, set_inverter_1);


/**
 * @brief read callback for the inverter_1 attribute
 * @param  dev              My Param doc
 * @param  attr             My Param doc
 * @param  buf              My Param doc
 * @return ssize_t number of bytes written
 */
static ssize_t show_inverter_2(struct device *dev,
                  struct device_attribute *attr, char *buf)        // called on read/cat from user space
{
	struct imx_port *sport = imx_uart_ports[current_port];
	if(sport ->users > 0)
	{
		Din_get_IO_status(MCU_INVERTER_2_IO);
		usleep_range(100000, 100500);
	}
    return sprintf(buf, "%d\n", sport->inverter_2_status);
}

/**
 * @brief write callback for the inverter_1 attribute
 * @param  dev              My Param doc
 * @param  attr             My Param doc
 * @param  buf              My Param doc
 * @param  len              My Param doc
 * @return ssize_t 
 */
static ssize_t set_inverter_2(struct device *dev,
                 struct device_attribute *attr,
                 const char *buf, size_t len)        // called on echo/write from user space
{
	struct imx_port *sport = imx_uart_ports[current_port];
	if(sport ->users<= 0)
	{
		printk("no user open driver\n");
		return len;
	}
	if(buf[0] == '0')
	{
		sport->inverter_2_status = 0;
	}
	else if(buf[0] == '1')
	{
		sport->inverter_2_status = 1;
	}
	else
	{
		printk("err IO input");
		return len;
	}
	Din_set_io(MCU_INVERTER_2_IO,(!!sport->inverter_2_status));
    return len;
}
static DEVICE_ATTR(inverter_1, S_IWUSR|S_IRUSR, show_inverter_2, set_inverter_2);


/**
 * @brief read callback for the inverter_2 attribute
 * @param  dev              My Param doc
 * @param  attr             My Param doc
 * @param  buf              My Param doc
 * @return ssize_t number of bytes written
 */
static ssize_t show_inverter_3(struct device *dev,
                  struct device_attribute *attr, char *buf)        // called on read/cat from user space
{
	struct imx_port *sport = imx_uart_ports[current_port];
	if(sport ->users > 0)
	{
		Din_get_IO_status(MCU_INVERTER_3_IO);
		usleep_range(100000, 100500);
	}
    return sprintf(buf, "%d\n", sport->inverter_3_status);
}

/**
 * @brief write callback for the inverter_2 attribute
 * @param  dev              My Param doc
 * @param  attr             My Param doc
 * @param  buf              My Param doc
 * @param  len              My Param doc
 * @return ssize_t 
 */
static ssize_t set_inverter_3(struct device *dev,
                 struct device_attribute *attr,
                 const char *buf, size_t len)        // called on echo/write from user space
{
	struct imx_port *sport = imx_uart_ports[current_port];
	if(sport ->users<= 0)
	{
		printk("no user open driver\n");
		return len;
	}
	if(buf[0] == '0')
	{
		sport->inverter_3_status = 0;
	}
	else if(buf[0] == '1')
	{
		sport->inverter_3_status = 1;
	}
	else
	{
		printk("err IO input");
		return len;
	}
	Din_set_io(MCU_INVERTER_3_IO,(!!sport->inverter_3_status));
    return len;
}
static DEVICE_ATTR(inverter_2, S_IWUSR|S_IRUSR, show_inverter_3, set_inverter_3);


/**
 * @brief read callback for the con_power attribute
 * @param  dev              My Param doc
 * @param  attr             My Param doc
 * @param  buf              My Param doc
 * @return ssize_t number of bytes written
 */
static ssize_t show_con_power(struct device *dev,
                  struct device_attribute *attr, char *buf)        // called on read/cat from user space
{
	struct imx_port *sport = imx_uart_ports[current_port];
	if(sport ->users > 0)
	{
		Din_get_IO_status(MCU_CON_PWREN_IO);
		usleep_range(100000, 100500);
	}
    return sprintf(buf, "%d\n", sport->con_power_status);
}

/**
 * @brief write callback for the con_power attribute
 * @param  dev              My Param doc
 * @param  attr             My Param doc
 * @param  buf              My Param doc
 * @param  len              My Param doc
 * @return ssize_t 
 */
static ssize_t set_con_power(struct device *dev,
                 struct device_attribute *attr,
                 const char *buf, size_t len)        // called on echo/write from user space
{
	struct imx_port *sport = imx_uart_ports[current_port];
	if(sport ->users<= 0)
	{
		printk("no user open driver\n");
		return len;
	}
	if(buf[0] == '0')
	{
		sport->con_power_status = 0;
	}
	else if(buf[0] == '1')
	{
		sport->con_power_status = 1;
	}
	else
	{
		printk("err IO input");
		return len;
	}
	Din_set_io(MCU_CON_PWREN_IO,(!!sport->con_power_status));
    return len;
}
static DEVICE_ATTR(con_power, S_IWUSR|S_IRUSR, show_con_power, set_con_power);



/**
 * @brief read callback for the network_4g_power attribute
 * @param  dev              My Param doc
 * @param  attr             My Param doc
 * @param  buf              My Param doc
 * @return ssize_t number of bytes written
 */
static ssize_t show_network_4g_power(struct device *dev,
                  struct device_attribute *attr, char *buf)        // called on read/cat from user space
{
	struct imx_port *sport = imx_uart_ports[current_port];
	if(sport ->users > 0)
	{
		Din_get_IO_status(MCU_NETWORK_4G_PWREN_IO);
		usleep_range(100000, 100500);
	}
    return sprintf(buf, "%d\n", sport->network_4g_power_status);
}

/**
 * @brief write callback for the network_4g_power attribute
 * @param  dev              My Param doc
 * @param  attr             My Param doc
 * @param  buf              My Param doc
 * @param  len              My Param doc
 * @return ssize_t 
 */
static ssize_t set_network_4g_power(struct device *dev,
                 struct device_attribute *attr,
                 const char *buf, size_t len)        // called on echo/write from user space
{
	struct imx_port *sport = imx_uart_ports[current_port];
	if(sport ->users<= 0)
	{
		printk("no user open driver\n");
		return len;
	}
	if(buf[0] == '0')
	{
		sport->network_4g_power_status = 0;
	}
	else if(buf[0] == '1')
	{
		sport->network_4g_power_status = 1;
	}
	else
	{
		printk("err IO input");
		return len;
	}
	Din_set_io(MCU_NETWORK_4G_PWREN_IO,(!!sport->network_4g_power_status));
    return len;
}
static DEVICE_ATTR(network_4g_power, S_IWUSR|S_IRUSR, show_network_4g_power, set_network_4g_power);


/**
 * @brief read callback for the temperature attribute
 * @param  dev              My Param doc
 * @param  attr             My Param doc
 * @param  buf              My Param doc
 * @return ssize_t number of bytes written
 */
static ssize_t show_temperature(struct device *dev,
                  struct device_attribute *attr, char *buf)        // called on read/cat from user space
{
	struct imx_port *sport = imx_uart_ports[current_port];
    int integer_part, decimal_part;
    int16_t temp_raw = sport->temperature;
    if (temp_raw < 0)
    {
        // handle negative values
        temp_raw = -temp_raw;
        integer_part = -(temp_raw / 2);
        decimal_part = (temp_raw % 2) * 50;  // 0 or 50
    }
    else
    {
        integer_part = temp_raw / 2;
        decimal_part = (temp_raw % 2) * 50;
    }
    //printk("Temp %d : %d.%02d \n",temp_raw, integer_part, decimal_part);
    return sprintf(buf, " %d.%02d\n", integer_part, decimal_part);
}

static DEVICE_ATTR(temperature, S_IRUSR, show_temperature, NULL);




/**
 * @brief Add a mcu compatible device into the device list
 * 
 * @param sport the mcu device going to be added
 * @return int 0 for success / other number for failure
 */
int mcu_device_add(struct imx_port *sport)
{
	INIT_LIST_HEAD(&(sport->device_entry));

	mutex_lock(&device_list_lock);
	list_add(&(sport->device_entry), &device_list);
	mutex_unlock(&device_list_lock);

	return 0;
}

/**
 * @brief Remove a mcu compatible device from the device list
 * 
 * @param sport the mcu device going to be removed
 * @return int 0 for success / other number for failure
 */
int mcu_device_remove(struct imx_port *sport)
{
	mutex_lock(&device_list_lock);
	list_del(&(sport->device_entry));
	mutex_unlock(&device_list_lock);

	return 0;
}



#define MAX_BUFFER_SIZE 128


/**
 * @brief initialise the circular buffers
 * @param  sport            UART port object
 * @return int 
 */
static int uart_init_buffer(struct imx_port *sport)
{
	int ret = 0;

	/* allocate the RX ring buffer if it is NULL */
	if (NULL == sport->Rx_circ_buf.buf)
	{
		sport->Rx_circ_buf.buf = kmalloc(UART_CIRC_LENGTH * sizeof(char), GFP_KERNEL);
		if (NULL == sport->Rx_circ_buf.buf)
		{
			printk(KERN_ERR "%s :can not get kernel memory!\n", __FUNCTION__);
			ret = -ENOMEM;
			goto out;
		}
	}

	/* allocate the TX ring buffer if it is NULL */
	if (NULL == sport->Tx_circ_buf.buf)
	{
		sport->Tx_circ_buf.buf = kmalloc(UART_CIRC_LENGTH * sizeof(char), GFP_KERNEL);
		if (NULL == sport->Tx_circ_buf.buf)
		{
			printk(KERN_ERR "%s :can not get kernel memory!\n", __FUNCTION__);
			if (NULL != sport->Rx_circ_buf.buf)
			{
				kfree(sport->Rx_circ_buf.buf);
				sport->Rx_circ_buf.buf = NULL;
			}	
			
			ret = -ENOMEM;
			goto out;
		}
		//printk("%s() %d circ->buf = %p,Tx_circ_buf = %d\n",__func__,__LINE__,sport->Tx_circ_buf.buf,sport->Tx_circ_buf);
	}

	/* reset the ring buffers */
	//dev->size = MAX_BUFFER_SIZE;
	sport->Rx_circ_buf.head = 0;
	sport->Rx_circ_buf.tail = 0;
	sport->Tx_circ_buf.head = 0;
	sport->Tx_circ_buf.tail = 0;	
	printk("%s() %d \n",__func__,__LINE__);
out:
	return ret;
}



/**
 * @brief release the circular buffers
 * @param  sport            UART port object
 * @return int 
 */
static int uart_deinit_buffer(struct imx_port *sport)
{
	int ret = 0;

	if(sport->Rx_circ_buf.buf != NULL)
	{
		kfree(sport->Rx_circ_buf.buf);
		sport->Rx_circ_buf.buf = NULL;
	}
	if(sport->Tx_circ_buf.buf != NULL)
	{
		kfree(sport->Tx_circ_buf.buf);
		sport->Tx_circ_buf.buf = NULL;
	}
	sport->Rx_circ_buf.head = 0;
	sport->Rx_circ_buf.tail = 0;
	sport->Tx_circ_buf.head = 0;
	sport->Tx_circ_buf.tail = 0;
	return ret;
}

/**
 * @brief copy data out of the RX ring buffer
 * @param  dest_buf         destination buffer
 * @param  circ             ring buffer
 * @param  dest_buf_length  bytes already present in dest_buf
 * @return int number of bytes now present in dest_buf
 */
int get_data_from_circ(char *dest_buf,struct circ_buf *circ,int dest_buf_length)
{
	int cnt = 0;
	int c = 0;
	int ret = 0;
	cnt = CIRC_CNT(circ->head,circ->tail,UART_CIRC_LENGTH);
	if(cnt > 0)
	{
		while (1)//(cnt != 0)
		{
			/* bytes available from head to the end of the RX ring buffer */
			c = CIRC_CNT_TO_END(circ->head, circ->tail, UART_CIRC_LENGTH);
			//printk("%s() %d c = %d,head = %d,tail= %d,test_buf_length =%d\n",__func__,__LINE__,c,circ->head, circ->tail,dest_buf_length);
			if (cnt < c)
				c = cnt;
			if (c <= 0)
				break;
			
			//
			memcpy(dest_buf+dest_buf_length,circ->buf+circ->tail, c);

			circ->tail = (circ->tail + c) & (UART_CIRC_LENGTH - 1);
			cnt -= c;
			dest_buf_length += c;
		}
		cnt = 0;
		c = 0;
		ret = dest_buf_length;
	}
	else
	{
		ret = 0;
	}
	return ret;
}

/**
 * @brief RX work callback
 * @param  work             My Param doc
 */
static void irq_work(struct work_struct *work)
{
	//int head = 0;
	//int cnt = 0;
	int c = 0;
	static int test_buf_length = 0;
	
	//static int Din_header_index = 0;

	// char Din_ioport = 0;
	// char Din_iopin = 0;
	// char Din_iovalue = 0;
	//int i = 0;
	struct imx_port *sport = imx_uart_ports[current_port];
	struct circ_buf *circ =  &sport->Rx_circ_buf;
	//struct imx_port *sport = imx_uart_ports[current_port];
	//head = circ->head;
start:
	test_buf_length = get_data_from_circ(data_buf,circ,test_buf_length);


	if(sport->updata_mode)
	{
		mutex_lock(&(sport->buf_lock));
		if(kfifo_in(&sport->rx_fifo,data_buf,test_buf_length))
		{
			// printk("test_buf_length = %d\n",test_buf_length);
			// for(;i<test_buf_length;i++)
			// {
			// 	printk("%02x ",data_buf[i]);
			// }
			// printk("\n");
			sport->rx_buflen += test_buf_length;
			test_buf_length = 0;
		}
		else
		{
			dev_err(sport->dev,"kfifo_in fail,fifo is full\n");

		}
		mutex_unlock(&(sport->buf_lock));
		
	}
	else
	{
		test_buf_length = Din_data_analysis(data_buf,test_buf_length);
	}

	c = CIRC_CNT_TO_END(circ->head, circ->tail, UART_CIRC_LENGTH);
	if(c > 0)
	{
		printk("%s() %d c= %d,restart\n",__func__,__LINE__,c);
		goto start;
	}

	if(sport->rx_buflen > 0)
	{
		wake_up_interruptible(&sport->waitqueue);

	}
	
	//printk("%s() %d\n",__func__,__LINE__);
}
/*
 * @description        : open the device
 * @param - inode     : inode passed to the driver
 * @param - filp      : device file; struct file has a private_data member
 *                     private_data is normally set to the device struct in open().
 * @return            : 0 on success, negative on failure
 */
static int mcu_open(struct inode *inode, struct file *filp)
{
	int status = 0;
	struct imx_port *sport = filp->private_data;//imx_uart_ports[current_port];
	//struct uart_port *port = &sport->port;

	mutex_lock(&device_list_lock);
	/* Find the mcu data in device_entry with matched dev_t in inode. */
	list_for_each_entry(sport, &device_list, device_entry) {
		if (sport->devt == inode->i_rdev) {
			status = 0;
			break;
		}
	}

	if (status) {
		pr_debug("mcu: nothing for minor %d\n", iminor(inode));
		goto err_find_dev;
	}

	/*
	 * The workqueue, its work items and the wait queue are created once in
	 * mcu_probe() and destroyed in mcu_remove(), so that repeated
	 * open()/close() cycles no longer leak a workqueue (and its worker
	 * thread) on every close.  The work itself is kicked on the first open
	 * below, once the buffers exist.
	 */
	sport->last_receive_time = jiffies;
	if(kfifo_alloc(&sport->rx_fifo,RX_FIFO_SIZE,GFP_KERNEL))
	{
		status = -ENOMEM;
		goto err_find_dev;
	}
	sport->rx_buflen = 0;
	if(sport->users == 0){
		mod_timer(&sport->keep_live_timer, jiffies + HZ);
	}
	
	if(sport->users < USERS_MAX){
		sport->users++;
	}else{
		status = -ENOMEM;
		goto err_find_dev;
	}
	
	sport->user_pid[sport->users - 1] = task_pid_nr(current);
	// int x = 0;
	// for(x = 0;x <sport->users ; x ++){
	// 	printk(KERN_INFO "Device opened by process with PID: %d\n", sport->user_pid[x]);
	// }
    
	uart_init_buffer(sport);
	imx_uart_startup(sport);
	imx_uart_set_clk(sport);

	if (sport->users == 1) {
		/* first user: the buffers exist now, start the async work */
		queue_work(sport->workqueue, &sport->rx_work);
		queue_work(sport->workqueue, &sport->rst_work);
	}

	mutex_unlock(&device_list_lock);
	/* Map the data location to the file data pointer. */
	filp->private_data = sport;
	/* This a character device, so it is not seekable. */
	Din_get_version();
	Din_get_status();
	Din_get_IO_status(MCU_ALL_IO);
	nonseekable_open(inode, filp);

	return 0;

//err_alloc_tx_buf:
	//kfifo_free(&lrdata->rx_fifo);
	//kfree(lrdata->rx_buf);
	//lrdata->rx_buf = NULL;
err_find_dev:
	mutex_unlock(&device_list_lock);

	return status;

}

/**
 * @brief send bytes over the UART
 * @param  buf              data to send
 * @param  length           data length
 * @return int number of bytes actually sent
 */
int uart_send(char *buf,int length)
{
	int c, ret = 0;
	int count = length;
	unsigned long flags;
	struct imx_port *sport = imx_uart_ports[current_port];
	struct circ_buf *circ = &sport->Tx_circ_buf;
	spin_lock_irqsave(&sport->lock, flags);
	while (sport) {
		c = CIRC_SPACE_TO_END(circ->head, circ->tail, UART_CIRC_LENGTH);
		if (count < c)
			c = count;
		if (c <= 0)
			break;
		//printk("%s() %d c = %d,head = %d,circ->buf = %p\n",__func__,__LINE__,c,circ->head,circ->buf);
		memcpy(circ->buf + circ->head, buf, c);
		circ->head = (circ->head + c) & (UART_CIRC_LENGTH - 1);
		buf += c;
		count -= c;
		ret += c;
	}
	//printk("%s() %d c = %d,head = %d,circ->buf = %p,circ = %p\n",__func__,__LINE__,c,circ->head,circ->buf,circ);
	/* kick TX if the TX ring buffer is not empty */
	if (!uart_circ_empty(circ))
	{
		imx_uart_start_tx(sport);
	}
	spin_unlock_irqrestore(&sport->lock, flags);
	return ret;
}


/*
 * @description        : write to the device 
 * @param - filp      : device file, i.e. the open file descriptor
 * @param - buf       : data to write to the device
 * @param - cnt       : number of bytes to write
 * @param - offt      : offset from the beginning of the file
 * @return            : bytes written, or a negative value on failure
 */
static ssize_t mcu_write(struct file *filp, const char __user *buf, size_t cnt, loff_t *offt)
{
	char recv_buf[UART_CIRC_LENGTH];
	//char result[UART_CIRC_LENGTH];
	//char send_length = 0;
	//char *write_buf_head = write_buf;
	//int c =0;
	int ret = 0;
	int count = cnt;
	//struct circ_buf *circ;
	
	struct imx_port *sport = imx_uart_ports[current_port];
	//printk("%s() %d cnt = %d\n",__func__,__LINE__,cnt);
	
	if(count > UART_CIRC_LENGTH)
	{
		count  = UART_CIRC_LENGTH;
		printk("%s() %d over length\n",__func__,__LINE__);
	}

	if(copy_from_user(recv_buf, buf, count) == 0)
	{
		if(sport->updata_mode)
		{
			ret = uart_send(recv_buf,count);
			//ret = Din_send_lora(recv_buf,count);
		}
		else
		{
			ret = Din_send_lora(recv_buf,count);
		}
		
	}
	else
	{
		printk("%s() %d \n",__func__,__LINE__);
	}
	

//out:		
	
	return ret;	
}

/**
 * @brief min of the space left from head and from tail to the end of the buffer
 * @param  head             ring buffer head
 * @param  tail             ring buffer tail
 * @param  size             buffer size
 * @return int min of the space left from head and tail to the buffer end
 */
int circ_cnt_to_end(int head, int tail,int size)
{
	int end = (size) - (tail); 
	int n = ((head) + end) & ((size)-1); 
	int ret = n < end ? n : end;
	printk("%s() %d  end = %d,head = %d,n= %d,ret = %d\n",__func__,__LINE__,end,head,n,ret);
	return ret;
}

/**
 * @brief read() implementation
 * @param  filp             My Param doc
 * @param  buf              My Param doc
 * @param  count            My Param doc
 * @param  f_pos            My Param doc
 * @return ssize_t 
 */
ssize_t mcu_read(struct file *filp, char __user *buf, size_t count,loff_t *f_pos)
{
	struct imx_port *sport ;//= imx_uart_ports[current_port];
	ssize_t ret = -EFAULT;	
	int c= 0;
	//int i = 0;
	//char data_buf[UART_CIRC_LENGTH] = {0};
	//int ret = 0;
	sport = filp->private_data;

	
	if (filp->f_flags & O_NONBLOCK)	{ /* non-blocking access */
		if(sport->rx_buflen == 0)
		{
			pr_debug("file_read failed rx_buflen = %d\n",sport->rx_buflen);
			return -EAGAIN;
		}
	} else {/* blocking access */
 		ret = wait_event_interruptible(sport->waitqueue, (sport->rx_buflen > 0)); 
		if (ret) {
			pr_err("wait_event_interruptible ret = %d\n",ret);
			return ret;
		}
	}
	mutex_lock(&(sport->buf_lock));
	ret = kfifo_to_user(&sport->rx_fifo,(void *)buf,count,&c);
	sport->rx_buflen = kfifo_len(&sport->rx_fifo);
	//printk("%s %d size = %d,lrdata->rx_buflen = %d,c = %d,ret = %d\n",__func__,__LINE__,count,sport->rx_buflen,c,ret);
	//dev_dbg(sport->dev,"%s %d size = %d,lrdata->rx_buflen = %d,c = %d,ret = %d\n",__func__,__LINE__,count,sport->rx_buflen,c,ret);

	// printk("read[%d]:\n", c);
	// for(i = 0; i < c; i++) {
	// 	printk("%02x ",buf[i]);

	// }
	// printk("\n");

	if(c > 0)
	{
		print_hex_dump_debug("sx126x rec: ",DUMP_PREFIX_NONE,count,1,buf,count,true);
	}
	mutex_unlock(&(sport->buf_lock));
	return c;
}

/**
 * @brief release() implementation
 * @param  inode            My Param doc
 * @param  filp             My Param doc
 * @return int 
 */
static int mcu_release(struct inode *inode, struct file *filp)
{
	struct imx_port *sport;
	//struct lora_struct *lrdata;
	
	pr_debug("mcu: close file\n");
	
	sport = filp->private_data;

	mutex_lock(&device_list_lock);
	filp->private_data = NULL;
	
	if (sport->users > 0)
		sport->users--;
	
	/* Last close */
	if (sport->users == 0) {
		imx_uart_stop_rx(sport);
		/* stop the producers, drain the work, only then free the buffers */
		del_timer_sync(&sport->timer);
		del_timer_sync(&sport->keep_live_timer);
		cancel_work_sync(&sport->rx_work);
		cancel_work_sync(&sport->rst_work);
		uart_deinit_buffer(sport);
		kfifo_free(&sport->rx_fifo);
	}
	//lrdata->ops->deinit(lrdata);
	mutex_unlock(&device_list_lock);


	return 0;
}


/**
 * mcu_ready2write - Is ready to be written
 * @lrdata:	sport device
 *
 * Return:	1 / 0 for ready / not ready
 */
static long
mcu_ready2write(struct imx_port *sport)
{
	long ret;

	/* Mutex is not lock, than it is not writing. */
	ret = mutex_is_locked(&(sport->buf_lock)) ? 0 : 1;
	return ret;
}

/**
 * mcu_ready2read - Is ready to be read
 * @sport:	sport device
 *
 * Return:	1 / 0 for ready / not ready
 */
static long
mcu_ready2read(struct imx_port *sport)
{

	long ret;
	ret = (sport->rx_buflen > 0 )? 1 : 0;
	return ret;
}

/**
 * @brief poll() implementation
 * @param  filp             My Param doc
 * @param  wait             My Param doc
 * @return unsigned int 
 */
static unsigned int mcu_poll(struct file *filp, poll_table *wait)
{
	struct imx_port *sport ;//= imx_uart_ports[current_port];
	unsigned int mask;
	pr_debug("mcu: poll file\n");

	sport = filp->private_data;
	if (sport == NULL)
		return -EBADFD;
	/* Register the file into wait queue for multiplexing. */
	poll_wait(filp, &sport->waitqueue, wait);
	/* Check ready to write / read. */
	mask = 0;
	if (mcu_ready2write(sport))
		mask |= POLLOUT | POLLWRNORM;
	if (mcu_ready2read(sport))
		mask |= POLLIN | POLLRDNORM;
	
	
	return mask;
}

/**
 * @brief ioctl() implementation
 * @param  filp             My Param doc
 * @param  cmd              My Param doc
 * @param  arg              My Param doc
 * @return long 
 */
static long mcu_ioctl(struct file *filp, unsigned int cmd, unsigned long arg)
{
	long ret;
	int *pval;
	uint8_t st8;
	int status;
	struct imx_port *sport = imx_uart_ports[current_port];
	pr_debug("MCU: ioctl file (cmd=0x%X)\n", cmd);

	ret = -ENOTTY;
	pval = (void __user *)arg;

	status = copy_from_user(&st8, pval, sizeof(uint8_t));
	printk("%s %d \n",__func__,__LINE__);
	/* I/O control by each command. */
	switch (cmd) {
	/* Set & read the state of the LoRa device. */
	case MCU_SET_UPDATA_MODE:
		printk("%s %d updata_mode = %d -> %d \n",__func__,__LINE__,sport->updata_mode,st8);
		if(st8 == 1)
		{

			Din_updata_mode();
		}
		sport->updata_mode = st8;
		
		break;
	default:
		ret = -ENOTTY;
	}

	return ret;
}


/* device file operations */
static struct file_operations mcu_fops = {
	.owner = THIS_MODULE,
	.read		= mcu_read,
	.write		= mcu_write,
	.poll       = mcu_poll,
	.open		= mcu_open,
	.release	= mcu_release,
	.unlocked_ioctl = mcu_ioctl,
	.llseek		= no_llseek,
};

static int reset_gpio_init(int gpio)
{
	int status = 0;

	status =  gpio_request(gpio, NULL);
	if (status != 0) {  
		return -EIO; 
	}
	
	status = gpio_direction_output(gpio, !MCU_RESET_LEVEL);
	gpio_set_value(gpio,!MCU_RESET_LEVEL);
	return status;
}

static void reset_gpio_deinit(void)
{
	struct imx_port *sport = imx_uart_ports[current_port];
	if(sport -> reset_gpio > 0){
		gpio_free(sport -> reset_gpio);
	}
	
}

//static struct lock_class_key port_lock_key;

/*
 * @description        : platform driver probe, called after the driver
 *                     matched a device
 * @param - pdev      : platform device
 * @return            : 0 on success, negative on failure
 */
static int mcu_probe(struct platform_device *pdev)
{	
	struct imx_port *sport;
	void __iomem *base;
	int ret = 0;

	struct resource *res;
	int txirq, rxirq, rtsirq;
	struct device *dev;
	unsigned long minor;
	//sport = devm_kzalloc(&pdev->dev, sizeof(*sport), GFP_KERNEL);// memory allocated this way is freed automatically when the device goes away
	sport = kzalloc(sizeof(struct imx_port), GFP_KERNEL);
	if (!sport)
		return -ENOMEM;
	ret = imx_uart_probe_dt(sport, pdev);// read the UART properties from the device tree; 0 on success, 1 if CONFIG_OF is off 
	if (ret > 0)
		imx_uart_probe_pdata(sport, pdev);
	else if (ret < 0)
		return ret;
	if (sport->line >= ARRAY_SIZE(imx_uart_ports)) {
		dev_err(&pdev->dev, "serial%d out of range\n",
			sport->line);
		return -EINVAL;
	}

	#ifdef TEST_DRIVER
	printk("driver for test\n");
	#endif

	res = platform_get_resource(pdev, IORESOURCE_MEM, 0);// get the <reg> resource from the device tree
	//printk("%s() %d res=0x%x\n",__func__,__LINE__,res);
	base = devm_ioremap_resource(&pdev->dev, res);// request and map the device memory; returns a virtual address or ERR_PTR
	if (IS_ERR(base))
		return PTR_ERR(base);

	spin_lock_init(&sport->lock);
	rxirq = platform_get_irq(pdev, 0);
	txirq = platform_get_irq_optional(pdev, 1);
	rtsirq = platform_get_irq_optional(pdev, 2);

	
	sport->dev = &pdev->dev;
	sport->mapbase = res->start;
	sport->membase = base;
	sport->fifosize = 32;
	sport->baud = UART_BAUND;
	sport->updata_mode = 0;
	sport-> mcu_pwr_status = 1;
    sport->temperature =-1998;// initial value (-99.98 degC)
	memcpy(sport->version_str,"00.00.00",9);
	memcpy(sport->inverter_factory_str,"unknown",8);
	memcpy(sport->mcu_mode_str,"unknown",8);

	/*
	 * Module-lifetime resources: create them once here and destroy them in
	 * mcu_remove().  Creating them in mcu_open() used to leak a workqueue
	 * (and its worker thread) on every open/close cycle.
	 */
	sport->workqueue = create_workqueue("mcu_workqueue");
	if (!sport->workqueue) {
		dev_err(&pdev->dev, "create_workqueue failed\n");
		kfree(sport);
		return -ENOMEM;
	}
	INIT_WORK(&sport->rx_work, irq_work);
	INIT_WORK(&sport->rst_work, rst_work);
	init_waitqueue_head(&sport->waitqueue);

	mutex_lock(&minors_lock);
	minor = find_first_zero_bit(minors, N_MCU_MINORS);

	if (minor < N_MCU_MINORS) {

		set_bit(minor, minors);

		sport->devt = MKDEV(mcu_drv.major, minor);
		//printk("%s() %d mcu_drv.mcu_class = %p ,sport->dev = %p,sport->devt = %d,sport = %p,sport->line = %d\n",__func__,__LINE__, mcu_drv.mcu_class,sport->dev,sport->devt,sport,sport->line);

		dev = device_create(mcu_drv.mcu_class,
				sport->dev,
				sport->devt,
				sport,
				"mcu%d",
				sport->line);

		platform_set_drvdata(pdev, sport);

		mcu_device_add(sport);

		ret = PTR_ERR_OR_ZERO(dev);
	}
	else {
		/* No more mcu device available. */
	
		ret = -ENODEV;
		goto probe_fail;
	}
	sport->reset_gpio = of_get_named_gpio(pdev->dev.of_node, "rst-gpio", 0);
	printk("reset_gpio = %d\n", sport->reset_gpio);
	if(sport->reset_gpio >  0){
		reset_gpio_init(sport->reset_gpio);
	}
	ret = device_create_file(dev, &dev_attr_ev_red);
	if (ret != 0) {
		dev_err(dev,
			"Failed to create dev_attr_ev_red sysfs files: %d\n", ret);
		goto probe_fail;
	}
	ret = device_create_file(dev, &dev_attr_ev_green);
	if (ret != 0) {
		dev_err(dev,
			"Failed to create dev_attr_ev_green sysfs files: %d\n", ret);
		goto probe_fail;
	}
	ret = device_create_file(dev, &dev_attr_mcu_version);
	if (ret != 0) {
		dev_err(dev,
			"Failed to create dev_attr_mcu_version sysfs files: %d\n", ret);
		goto probe_fail;
	}

	ret = device_create_file(dev, &dev_attr_inverter_factory);
	if (ret != 0) {
		dev_err(dev,
			"Failed to create dev_attr_inverter_factory sysfs files: %d\n", ret);
		goto probe_fail;
	}
	

	ret = device_create_file(dev, &dev_attr_hardware_version);
	if (ret != 0) {
		dev_err(dev,
			"Failed to create dev_attr_hardware_version sysfs files: %d\n", ret);
		goto probe_fail;
	}
	ret = device_create_file(dev, &dev_attr_mcu_mode);
	if (ret != 0) {
		dev_err(dev,
			"Failed to create dev_attr_mcu_mode sysfs files: %d\n", ret);
		goto probe_fail;
	}
	
	ret = device_create_file(dev, &dev_attr_updata_mode);
	if (ret != 0) {
		dev_err(dev,
			"Failed to create dev_attr_updata_mode sysfs files: %d\n", ret);
		goto probe_fail;
	}
	ret = device_create_file(dev, &dev_attr_inverter_0);
	if (ret != 0) {
		dev_err(dev,
			"Failed to create dev_attr_inverter_0 sysfs files: %d\n", ret);
		goto probe_fail;
	}
	ret = device_create_file(dev, &dev_attr_inverter_1);
	if (ret != 0) {
		dev_err(dev,
			"Failed to create dev_attr_inverter_1 sysfs files: %d\n", ret);
		goto probe_fail;
	}
	ret = device_create_file(dev, &dev_attr_inverter_2);
	if (ret != 0) {
		dev_err(dev,
			"Failed to create dev_attr_inverter_2 sysfs files: %d\n", ret);
		goto probe_fail;
	}
	ret = device_create_file(dev, &dev_attr_con_power);
	if (ret != 0) {
		dev_err(dev,
			"Failed to create dev_attr_con_power sysfs files: %d\n", ret);
		goto probe_fail;
	}
    ret = device_create_file(dev, &dev_attr_network_4g_power);
	if (ret != 0) {
		dev_err(dev,
			"Failed to create dev_attr_network_4g_power sysfs files: %d\n", ret);
		goto probe_fail;
	}
    ret = device_create_file(dev, &dev_attr_temperature);
	if (ret != 0) {
		dev_err(dev,
			"Failed to create dev_attr_temperature sysfs files: %d\n", ret);
		goto probe_fail;
	}
	ret = device_create_file(dev, &dev_attr_mcu_status);
	if (ret != 0) {
		dev_err(dev,
			"Failed to create dev_attr_mcu_status sysfs files: %d\n", ret);
		goto probe_fail;
	}
	ret = device_create_file(dev, &dev_attr_mcu_rst);
	if (ret != 0) {
		dev_err(dev,
			"Failed to create dev_attr_mcu_rst sysfs files: %d\n", ret);
		goto probe_fail;
	}
	
	// ret = device_create_file(dev, &dev_attr_build_time);
	// if (ret != 0) {
	// 	dev_err(dev,
	// 		"Failed to create dev_attr_build_time sysfs files: %d\n", ret);
	// 	goto probe_fail;
	// }
	timer_setup(&sport->timer, imx_uart_timeout, 0);
	timer_setup(&sport->keep_live_timer, imx_uart_keep_live_timeout, 0);
	
	sport->clk_ipg = devm_clk_get(&pdev->dev, "ipg");
	if (IS_ERR(sport->clk_ipg)) {
		ret = PTR_ERR(sport->clk_ipg);
		dev_err(&pdev->dev, "failed to get ipg clk: %d\n", ret);
		goto probe_fail;
	}
	sport->clk_per = devm_clk_get(&pdev->dev, "per");
	if (IS_ERR(sport->clk_per)) {
		ret = PTR_ERR(sport->clk_per);
		dev_err(&pdev->dev, "failed to get per clk: %d\n", ret);
		goto probe_fail;
	}
	sport->uartclk = clk_get_rate(sport->clk_per);
	if (sport->uartclk > IMX_MODULE_MAX_CLK_RATE) {
		ret = clk_set_rate(sport->clk_per, IMX_MODULE_MAX_CLK_RATE);
		if (ret < 0) {
			dev_err(&pdev->dev, "clk_set_rate() failed\n");
			goto probe_fail;
		}
	}
	sport->uartclk = clk_get_rate(sport->clk_per);

	/* For register access, we only need to enable the ipg clock. */
	ret = clk_prepare_enable(sport->clk_ipg);
	if (ret) {
		dev_err(&pdev->dev, "failed to enable per clk: %d\n", ret);
		goto probe_fail;
	}
	/* initialize shadow register values */
	/* Disable interrupts before requesting them */
	imx_uart_reg_init(sport);
	
	clk_disable_unprepare(sport->clk_ipg);
	mutex_init(&(sport->buf_lock));

	ret = devm_request_irq(&pdev->dev, rxirq, imx_uart_int, 0,
				       dev_name(&pdev->dev), sport);
	if (ret) {
		dev_err(&pdev->dev, "failed to request irq: %d\n", ret);
		goto probe_fail;
	}
	imx_uart_ports[sport->line] = sport;
	current_port = sport->line;

	

	mutex_unlock(&minors_lock);
	return 0;

probe_fail:

	kfree(sport);
	mutex_unlock(&minors_lock);
	return ret;
}

/*
 * @description        : platform driver remove, called when the driver is unbound
 * @param - dev       : platform device
 * @return            : 0 on success, negative on failure
 */
static int mcu_remove(struct platform_device *dev)
{

	struct imx_port *sport = imx_uart_ports[current_port];

	/* Module-lifetime resources created in mcu_probe(). */
	if (sport && sport->workqueue) {
		flush_workqueue(sport->workqueue);
		destroy_workqueue(sport->workqueue);
		sport->workqueue = NULL;
	}

	device_remove_file(sport->dev, &dev_attr_ev_green);
	device_remove_file(sport->dev, &dev_attr_ev_red);
	device_remove_file(sport->dev, &dev_attr_mcu_version);
	device_remove_file(sport->dev, &dev_attr_inverter_factory);
	device_remove_file(sport->dev, &dev_attr_hardware_version);
	device_remove_file(sport->dev, &dev_attr_mcu_mode);
	device_remove_file(sport->dev, &dev_attr_inverter_0);
	device_remove_file(sport->dev, &dev_attr_inverter_1);
	device_remove_file(sport->dev, &dev_attr_inverter_2);
	device_remove_file(sport->dev, &dev_attr_mcu_status);
	device_remove_file(sport->dev, &dev_attr_updata_mode);
	device_remove_file(sport->dev, &dev_attr_mcu_rst);
    device_remove_file(sport->dev, &dev_attr_con_power);
    device_remove_file(sport->dev, &dev_attr_network_4g_power);
    device_remove_file(sport->dev, &dev_attr_temperature);    
	reset_gpio_deinit();
	current_port = 0;
	
	
	/* No more operations to the mcu device from user space. */
	mcu_device_remove(sport);
	mutex_lock(&minors_lock);
	device_destroy(mcu_drv.mcu_class, sport->devt);
	clear_bit(MINOR(sport->devt), minors);
	/* Clear the mcu device's data. */
	sport->dev = NULL;
	mutex_unlock(&minors_lock);

	/* Free the memory of the mcu device.  */
	kfree(sport);


	return 0;
}

struct imx_uart_data imx_uart_devdata[] = {
	[IMX6Q_UART] = {
		.uts_reg = IMX21_UTS,
		.devtype = IMX6Q_UART,
	},
};

/* device tree match table */
static const struct of_device_id mcu_of_match[] = {
	{ .compatible = "fsl,lora-uart", .data = &imx_uart_devdata[IMX6Q_UART], },
	{ /* sentinel */ }
};



static const struct platform_device_id imx_uart_devtype[] = {
	{
		.name = "lora-uart",
		.driver_data = (kernel_ulong_t) &imx_uart_devdata[IMX6Q_UART],
	}, {
		/* sentinel */
	}
};

/* platform driver */
static struct platform_driver mcu_platform_driver = {
	.id_table = imx_uart_devtype,
	.driver		= {
		.name	= "mcu",			/* driver name, used for device matching */
		.of_match_table	= mcu_of_match, /* device tree match table */
	},
	.probe		= mcu_probe,
	.remove		= mcu_remove,
};




#define IMX_CONSOLE	NULL


/**
 * @brief register a MCU driver
 * 
 * @param driver MCU driver going to be registered
 * @return int 0 for success / other for error
 */
int mcu_register_driver(struct mcu_driver *driver)
{
	dev_t dev;
	int alloc_ret, cdev_err;

	pr_debug("mcu: register %s\n", driver->name);
	printk("MCU DRIVER VERSION  %s \n",DRV_VERSION);
	/* Allocate a character device. */
	alloc_ret = alloc_chrdev_region(&dev,
					driver->minor_start,
					driver->num,
					driver->name);
	if (alloc_ret) {
		pr_err("mcu: Failed to allocate a character device\n");
		return alloc_ret;
	}
	/* Initial the character device driver. */
	driver->major = MAJOR(dev);
	cdev_init(&(driver->mcu_cdev), &mcu_fops);
	driver->mcu_cdev.owner = driver->owner;
	/* Add the character device driver into system. */
	cdev_err = cdev_add(&(driver->mcu_cdev), dev, driver->num);
	if (cdev_err) {
		pr_err("mcu: Failed to register a character device\n");
		/* Release the allocated character device. */
		if (alloc_ret == 0) {
			unregister_chrdev_region(dev, driver->num);
		}
		return cdev_err;
	}
	pr_debug("mcu: %s driver(major %d) installed\n",
			driver->name, driver->major);

	/* Create device class. */
	driver->mcu_class = class_create(driver->owner, driver->name);
	//printk("%s() %d mcu_drv.mcu_class = %p \n",__func__,__LINE__, mcu_drv.mcu_class);
	if (IS_ERR(driver->mcu_class)) {
		pr_err("mcu: Failed to create a class of device\n");
		/* Release the added character device. */
		if (cdev_err == 0)
			cdev_del(&(driver->mcu_cdev));
		/* Release the allocated character device. */
		if (alloc_ret == 0)
			unregister_chrdev_region(dev, driver->num);
		return PTR_ERR(driver->mcu_class);
	}
	pr_debug("mcu: %s class created\n", driver->name);

	return 0;
}

/**
 * @brief Unregister the mcu driver
 * 
 * @param driver mcu driver going to be unregistered
 * @return int int 0 for success / other for error
 */
int mcu_unregister_driver(struct mcu_driver *driver)
{
	dev_t dev = MKDEV(driver->major, driver->minor_start);
	
	pr_debug("mcu: unregister %s\n", driver->name);
	/* Delete device class. */

	class_destroy(driver->mcu_class);

	/* Delete the character device driver from system. */
	cdev_del(&(driver->mcu_cdev));

	/* Unregister the allocated character device. */
	unregister_chrdev_region(dev, driver->num);
	pr_debug("mcu: %s driver removed\n", driver->name);

	return 0;
}



/*
 * @description : module init
 * @param       : none
 * @return      : none
 */
static int __init mcu_init(void)
{
	mcu_register_driver(&mcu_drv);
	return platform_driver_register(&mcu_platform_driver);

}

/*
 * @description : module exit
 * @param       : none
 * @return      : none
 */
static void __exit mcu_exit(void)
{
	platform_driver_unregister(&mcu_platform_driver);
	/* Unregister the mcu driver. */
	mcu_unregister_driver(&mcu_drv);
}



module_init(mcu_init);
module_exit(mcu_exit);



MODULE_LICENSE("GPL");
MODULE_VERSION(DRV_VERSION);


