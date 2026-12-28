/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * mcu_driver - internal MCU protocol definitions
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 */

#ifndef __DIN_H__
#define __DIN_H__
#include "mcu_drv.h"
#ifdef TEST_DRIVER
#define DRV_VERSION "TEST_VERSION"
#else
#define DRV_VERSION "1.0.5"
#endif
#define DIN_PACKET_MAX_SIZE 512
#define DIN_PACKET_LENGTH 32


#define DIN_CMD_SEND_LORA 0XF0
#define DIN_CMD_SET_IO 0XF1
#define DIN_CMD_GET_VERSION 0xF2
#define DIN_CMD_GOTO_UPDATA 0xF3
#define DIN_CMD_GET_STATUS  0xF4
#define DIN_CMD_SET_POWER_OFF 0XF5
#define DIN_CMD_GET_IO_STATUS 0XF6
#define DIN_CMD_GET_MCU_MODE 0xF7
#define DIN_CMD_GET_TEMPERATURE 0XF8
#define DIN_CMD_REC_LORA 0XA0
#define DIN_CMD_REPORT_STATUS 0XA1
#define DIN_CMD_REPORT_VERSION 0XA2
#define DIN_CMD_REPORT_POWER_OFF 0XA3
#define DIN_CMD_REPORT_IO_STATUS 0XA4
#define DIN_CMD_REPORT_MCU_MODE 0XA5
#define DIN_CMD_REPORT_TEMPERATURE 0XA6

#define MCU_EV_RED_IO  0XBF //PB15
#define MCU_EV_GREEN_IO  0XC6 //PC6
#define MCU_INVERTER_1_IO 0XBC //PB12
#define MCU_INVERTER_2_IO 0XBD //PB13
#define MCU_INVERTER_3_IO 0XBE //PB14
#define MCU_CON_PWREN_IO 0XC7 //PC7
#define MCU_NETWORK_4G_PWREN_IO 0XC9 //PC9
#ifdef TEST_DRIVER
#define MCU_IOT_PWREN_IO 0xb4//0XCC //PC12
#else
#define MCU_IOT_PWREN_IO 0XCC //PC12
#endif

#define MCU_BATT_CHRG_IO 0Xb5 //PB5
#define MCU_DC_DET_IO    0XB7 //PB7
#define MCU_ALL_IO      0XFF
char Din_data_packing(const char cmd,const char *data,const unsigned char length,char *result);
char Din_set_io(const char IO,const char value);
char Din_send_lora(const char *data,const char length);
char Din_recv_io_status(char mask,char status);
int Din_data_analysis(char *data,int data_length);
char Din_get_version(void);
char Din_updata_mode(void);
char Din_get_mcu_mode(void);
char Din_get_temperature(void);
char Din_get_status(void);
char Din_poweroff(void);
char Din_get_IO_status(char io);
#endif // __DIN_H__

