/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * mcu_driver - i.MX UART backend declarations
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 */
#ifndef __IMX_UART_H__
#define __IMX_UART_H__
#include "mcu_drv.h"

#define IMX1_UTS 0xd0 /* UART Test Register on i.mx1 */
#define IMX21_UTS 0xb4 /* UART Test Register on all other i.mx*/

#define P2_MB_HARDWARE_VERSION_SRTAT 100
//u32 imx_uart_readl(struct imx_port *sport, u32 offset);
//void imx_uart_writel(struct imx_port *sport, u32 val, u32 offset);
void imx_uart_reg_init(struct imx_port *sport);

int imx_uart_startup(struct imx_port *sport);
void imx_uart_set_clk(struct imx_port *sport);
void imx_uart_start_tx(struct imx_port *sport);
void imx_uart_stop_rx(struct imx_port *sport);
void imx_uart_timeout(struct timer_list *t);
void imx_uart_keep_live_timeout(struct timer_list *t);

irqreturn_t imx_uart_int(int irq, void *dev_id);

int imx_uart_probe_dt(struct imx_port *sport,struct platform_device *pdev);
void imx_uart_probe_pdata(struct imx_port *sport,struct platform_device *pdev);

#endif //__IMX_UART_H__
