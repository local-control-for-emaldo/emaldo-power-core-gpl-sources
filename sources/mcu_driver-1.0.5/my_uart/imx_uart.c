/* SPDX-License-Identifier: GPL-2.0-or-later */
/*
 * mcu_driver - i.MX UART backend used by the MCU driver
 *
 * This file is derived from drivers/tty/serial/imx.c in the Linux kernel.
 * The original notice is preserved below:
 *
 *   Driver for Motorola/Freescale IMX serial ports
 *
 *   Based on drivers/char/serial.c, by Linus Torvalds, Theodore Ts'o.
 *
 *   Author: Sascha Hauer <sascha@saschahauer.de>
 *   Copyright (C) 2004 Pengutronix
 *
 * Modifications for mcu_driver: the port is driven as a plain character
 * device (no tty layer), RX/TX use private circular buffers, keep-alive and
 * MCU reset handling were added, and the register set was reduced to what
 * this board actually uses.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#include "imx_uart.h"
#include "din.h"
/* Register definitions */
#define URXD0 0x0  /* Receiver Register */
#define URTX0 0x40 /* Transmitter Register */
#define UCR1  0x80 /* Control Register 1 */
#define UCR2  0x84 /* Control Register 2 */
#define UCR3  0x88 /* Control Register 3 */
#define UCR4  0x8c /* Control Register 4 */
#define UFCR  0x90 /* FIFO Control Register */
#define USR1  0x94 /* Status Register 1 */
#define USR2  0x98 /* Status Register 2 */
#define UESC  0x9c /* Escape Character Register */
#define UTIM  0xa0 /* Escape Timer Register */
#define UBIR  0xa4 /* BRM Incremental Register */
#define UBMR  0xa8 /* BRM Modulator Register */
#define UBRC  0xac /* Baud Rate Count Register */
#define IMX21_ONEMS 0xb0 /* One Millisecond register */


/* UART Control Register Bit Fields.*/
#define URXD_DUMMY_READ (1<<16)
#define URXD_CHARRDY	(1<<15)
#define URXD_ERR	(1<<14)
#define URXD_OVRRUN	(1<<13)
#define URXD_FRMERR	(1<<12)
#define URXD_BRK	(1<<11)
#define URXD_PRERR	(1<<10)
#define URXD_RX_DATA	(0xFF<<0)
#define UCR1_ADEN	(1<<15) /* Auto detect interrupt */
#define UCR1_ADBR	(1<<14) /* Auto detect baud rate */
#define UCR1_TRDYEN	(1<<13) /* Transmitter ready interrupt enable */
#define UCR1_IDEN	(1<<12) /* Idle condition interrupt */
#define UCR1_ICD_REG(x) (((x) & 3) << 10) /* idle condition detect */
#define UCR1_RRDYEN	(1<<9)	/* Recv ready interrupt enable */
#define UCR1_RXDMAEN	(1<<8)	/* Recv ready DMA enable */
#define UCR1_IREN	(1<<7)	/* Infrared interface enable */
#define UCR1_TXMPTYEN	(1<<6)	/* Transimitter empty interrupt enable */
#define UCR1_RTSDEN	(1<<5)	/* RTS delta interrupt enable */
#define UCR1_SNDBRK	(1<<4)	/* Send break */
#define UCR1_TXDMAEN	(1<<3)	/* Transmitter ready DMA enable */
#define IMX1_UCR1_UARTCLKEN (1<<2) /* UART clock enabled, i.mx1 only */
#define UCR1_ATDMAEN    (1<<2)  /* Aging DMA Timer Enable */
#define UCR1_DOZE	(1<<1)	/* Doze */
#define UCR1_UARTEN	(1<<0)	/* UART enabled */
#define UCR2_ESCI	(1<<15)	/* Escape seq interrupt enable */
#define UCR2_IRTS	(1<<14)	/* Ignore RTS pin */
#define UCR2_CTSC	(1<<13)	/* CTS pin control */
#define UCR2_CTS	(1<<12)	/* Clear to send */
#define UCR2_ESCEN	(1<<11)	/* Escape enable */
#define UCR2_PREN	(1<<8)	/* Parity enable */
#define UCR2_PROE	(1<<7)	/* Parity odd/even */
#define UCR2_STPB	(1<<6)	/* Stop */
#define UCR2_WS		(1<<5)	/* Word size */
#define UCR2_RTSEN	(1<<4)	/* Request to send interrupt enable */
#define UCR2_ATEN	(1<<3)	/* Aging Timer Enable */
#define UCR2_TXEN	(1<<2)	/* Transmitter enabled */
#define UCR2_RXEN	(1<<1)	/* Receiver enabled */
#define UCR2_SRST	(1<<0)	/* SW reset */
#define UCR3_DTREN	(1<<13) /* DTR interrupt enable */
#define UCR3_PARERREN	(1<<12) /* Parity enable */
#define UCR3_FRAERREN	(1<<11) /* Frame error interrupt enable */
#define UCR3_DSR	(1<<10) /* Data set ready */
#define UCR3_DCD	(1<<9)	/* Data carrier detect */
#define UCR3_RI		(1<<8)	/* Ring indicator */
#define UCR3_ADNIMP	(1<<7)	/* Autobaud Detection Not Improved */
#define UCR3_RXDSEN	(1<<6)	/* Receive status interrupt enable */
#define UCR3_AIRINTEN	(1<<5)	/* Async IR wake interrupt enable */
#define UCR3_AWAKEN	(1<<4)	/* Async wake interrupt enable */
#define UCR3_DTRDEN	(1<<3)	/* Data Terminal Ready Delta Enable. */
#define IMX21_UCR3_RXDMUXSEL	(1<<2)	/* RXD Muxed Input Select */
#define UCR3_INVT	(1<<1)	/* Inverted Infrared transmission */
#define UCR3_BPEN	(1<<0)	/* Preset registers enable */
#define UCR4_CTSTL_SHF	10	/* CTS trigger level shift */
#define UCR4_CTSTL_MASK	0x3F	/* CTS trigger is 6 bits wide */
#define UCR4_INVR	(1<<9)	/* Inverted infrared reception */
#define UCR4_ENIRI	(1<<8)	/* Serial infrared interrupt enable */
#define UCR4_WKEN	(1<<7)	/* Wake interrupt enable */
#define UCR4_REF16	(1<<6)	/* Ref freq 16 MHz */
#define UCR4_IDDMAEN    (1<<6)  /* DMA IDLE Condition Detected */
#define UCR4_IRSC	(1<<5)	/* IR special case */
#define UCR4_TCEN	(1<<3)	/* Transmit complete interrupt enable */
#define UCR4_BKEN	(1<<2)	/* Break condition interrupt enable */
#define UCR4_OREN	(1<<1)	/* Receiver overrun interrupt enable */
#define UCR4_DREN	(1<<0)	/* Recv data ready interrupt enable */
#define UFCR_RXTL_SHF	0	/* Receiver trigger level shift */
#define UFCR_DCEDTE	(1<<6)	/* DCE/DTE mode select */
#define UFCR_RFDIV	(7<<7)	/* Reference freq divider mask */
#define UFCR_RFDIV_REG(x)	(((x) < 7 ? 6 - (x) : 6) << 7)
#define UFCR_TXTL_SHF	10	/* Transmitter trigger level shift */
#define USR1_PARITYERR	(1<<15) /* Parity error interrupt flag */
#define USR1_RTSS	(1<<14) /* RTS pin status */
#define USR1_TRDY	(1<<13) /* Transmitter ready interrupt/dma flag */
#define USR1_RTSD	(1<<12) /* RTS delta */
#define USR1_ESCF	(1<<11) /* Escape seq interrupt flag */
#define USR1_FRAMERR	(1<<10) /* Frame error interrupt flag */
#define USR1_RRDY	(1<<9)	 /* Receiver ready interrupt/dma flag */
#define USR1_AGTIM	(1<<8)	 /* Ageing timer interrupt flag */
#define USR1_DTRD	(1<<7)	 /* DTR Delta */
#define USR1_RXDS	 (1<<6)	 /* Receiver idle interrupt flag */
#define USR1_AIRINT	 (1<<5)	 /* Async IR wake interrupt flag */
#define USR1_AWAKE	 (1<<4)	 /* Aysnc wake interrupt flag */
#define USR2_ADET	 (1<<15) /* Auto baud rate detect complete */
#define USR2_TXFE	 (1<<14) /* Transmit buffer FIFO empty */
#define USR2_DTRF	 (1<<13) /* DTR edge interrupt flag */
#define USR2_IDLE	 (1<<12) /* Idle condition */
#define USR2_RIDELT	 (1<<10) /* Ring Interrupt Delta */
#define USR2_RIIN	 (1<<9)	 /* Ring Indicator Input */
#define USR2_IRINT	 (1<<8)	 /* Serial infrared interrupt flag */
#define USR2_WAKE	 (1<<7)	 /* Wake */
#define USR2_DCDIN	 (1<<5)	 /* Data Carrier Detect Input */
#define USR2_RTSF	 (1<<4)	 /* RTS edge interrupt flag */
#define USR2_TXDC	 (1<<3)	 /* Transmitter complete */
#define USR2_BRCD	 (1<<2)	 /* Break condition */
#define USR2_ORE	(1<<1)	 /* Overrun error */
#define USR2_RDR	(1<<0)	 /* Recv data ready */
#define UTS_FRCPERR	(1<<13) /* Force parity error */
#define UTS_LOOP	(1<<12)	 /* Loop tx and rx */
#define UTS_TXEMPTY	 (1<<6)	 /* TxFIFO empty */
#define UTS_RXEMPTY	 (1<<5)	 /* RxFIFO empty */
#define UTS_TXFULL	 (1<<4)	 /* TxFIFO full */
#define UTS_RXFULL	 (1<<3)	 /* RxFIFO full */
#define UTS_SOFTRST	 (1<<0)	 /* Software reset */


/**
 * @brief write an i.MX UART register
 * @param  sport            UART port object
 * @param  val              value to write
 * @param  offset           register offset
 */
void imx_uart_writel(struct imx_port *sport, u32 val, u32 offset)
{
	switch (offset) {
	case UCR1:
		sport->ucr1 = val;
		break;
	case UCR2:
		sport->ucr2 = val;
		break;
	case UCR3:
		sport->ucr3 = val;
		break;
	case UCR4:
		sport->ucr4 = val;
		break;
	case UFCR:
		sport->ufcr = val;
		break;
	default:
		break;
	}
	writel(val, sport->membase + offset);
}


/**
 * @brief read an i.MX UART register
 * @param  sport            UART port object
 * @param  offset           register offset
 * @return u32  register value
 */
u32 imx_uart_readl(struct imx_port *sport, u32 offset)
{
	switch (offset) {
	case UCR1:
		return sport->ucr1;
		break;
	case UCR2:
		/*
		 * UCR2_SRST is the only bit in the cached registers that might
		 * differ from the value that was last written. As it only
		 * automatically becomes one after being cleared, reread
		 * conditionally.
		 */
		if (!(sport->ucr2 & UCR2_SRST))
			sport->ucr2 = readl(sport->membase + offset);
		return sport->ucr2;
		break;
	case UCR3:
		return sport->ucr3;
		break;
	case UCR4:
		return sport->ucr4;
		break;
	case UFCR:
		return sport->ufcr;
		break;
	default:
		return readl(sport->membase + offset);
	}
}

/**
 * @brief get the UTS register offset
 * @param  sport            UART port object
 * @return unsigned UTS register offset
 */
static inline unsigned imx_uart_uts_reg(struct imx_port *sport)
{
	return sport->devdata->uts_reg;
}

/**
 * @brief check whether the port is an i.MX1 UART
 * @param  sport            UART port object
 * @return int 
 */
static inline int imx_uart_is_imx1(struct imx_port *sport)
{
	return sport->devdata->devtype == IMX1_UART;
}


/**
 * @brief check whether the port is an i.MX21 UART
 * @param  sport            UART port object
 * @return int 
 */
static inline int imx_uart_is_imx21(struct imx_port *sport)
{
	return sport->devdata->devtype == IMX21_UART;
}

/**
 * @brief check whether the port is an i.MX53 UART
 * @param  sport            UART port object
 * @return int 
 */
static inline int imx_uart_is_imx53(struct imx_port *sport)
{
	return sport->devdata->devtype == IMX53_UART;
}


/**
 * @brief check whether the port is an i.MX6Q UART
 * @param  sport            UART port object
 * @return int 
 */
static inline int imx_uart_is_imx6q(struct imx_port *sport)
{
	return sport->devdata->devtype == IMX6Q_UART;
}



/* called with port.lock taken and irqs off */
/**
 * @brief stop transmission
 * @param  sport            UART port object
 */
static void imx_uart_stop_tx(struct imx_port *sport)
{
	//struct imx_port *sport = (struct imx_port *)port;
	u32 ucr1;
	//printk("%s() %d \n",__func__,__LINE__);


	ucr1 = imx_uart_readl(sport, UCR1);
	imx_uart_writel(sport, ucr1 & ~UCR1_TRDYEN, UCR1);

}


/* called with port.lock taken and irqs off */
/**
 * @brief (re)arm the RX timer
 * @param  sport            UART port object
 */
static void imx_uart_enable_ms(struct imx_port *sport)
{
	//struct imx_port *sport = (struct imx_port *)port;
	//printk("%s() %d \n",__func__,__LINE__);
	mod_timer(&sport->timer, jiffies + 5);
	//printk("%s() %d \n",__func__,__LINE__);
	//mctrl_gpio_enable_ms(sport->gpios);
	//printk("%s() %d \n",__func__,__LINE__);
}



/* called with port.lock taken and irqs off */
/**
 * @brief feed the TX fifo (TX interrupt path)
 * @param  sport            UART port object
 */
static inline void imx_uart_transmit_buffer(struct imx_port *sport)
{
	//struct circ_buf *xmit = &sport->port.state->xmit;
	struct circ_buf *xmit = &sport->Tx_circ_buf;
	//struct circ_buf *Tx_circ_buf =  &imx_uart_ports[current_port]->Tx_circ_buf;
	//printk("%s() %d sport = %p,%p,%p\n",__func__,__LINE__,sport,xmit,sport->Tx_circ_buf);
	//printk("%s() %d xmit = %p,%p, Tx_circ_buf = %p\n",__func__,__LINE__,&sport->Tx_circ_buf,xmit,Tx_circ_buf);

	//if (uart_circ_empty(xmit) || uart_tx_stopped(&sport->port)) {
	if (uart_circ_empty(xmit)) { //need fixed
		imx_uart_stop_tx(sport);
		return;
	}
	//printk("%s() %d UART_CIRC_LENGTH = %d\n",__func__,__LINE__,UART_CIRC_LENGTH);
	//imx_uart_writel(sport, 0xAA, URTX0);
	while (!uart_circ_empty(xmit) &&
	       !(imx_uart_readl(sport, imx_uart_uts_reg(sport)) & UTS_TXFULL)) {
		/* send xmit->buf[xmit->tail]
		 * out the port here */
		//printk("%s() %d xmit->buf[xmit->tail] = 0x%02x,\n",__func__,__LINE__,xmit->buf[xmit->tail]);
		imx_uart_writel(sport, xmit->buf[xmit->tail], URTX0);
		xmit->tail = (xmit->tail + 1) & (UART_CIRC_LENGTH - 1);
		//sport->port.icount.tx++;
	}
	//printk("%s() %d \n",__func__,__LINE__);
	//if (uart_circ_chars_pending(xmit) < WAKEUP_CHARS)
		//uart_write_wakeup(&sport->port); need fixed
	if (uart_circ_empty(xmit))
		imx_uart_stop_tx(sport);
}





/* called with port.lock taken and irqs off */
/**
 * @brief start transmission
 * @param  sport            UART port object
 */
void imx_uart_start_tx(struct imx_port *sport)
{
	//struct imx_port *sport = (struct imx_port *)port;
	u32 ucr1;
	//u32 ucr4 ;
	//if (!sport->port.x_char && uart_circ_empty(&imx_uart_ports[current_port]->Tx_circ_buf))
	if (uart_circ_empty(&imx_uart_ports[current_port]->Tx_circ_buf))
		return;

	ucr1 = imx_uart_readl(sport, UCR1);
	imx_uart_writel(sport, ucr1 | UCR1_TRDYEN, UCR1);
	
}



/**
 * @brief RX interrupt handling
 * @param  irq              IRQ number
 * @param  dev_id           device id
 * @return irqreturn_t 
 */
static irqreturn_t __imx_uart_rxint(int irq, void *dev_id)
{
	struct imx_port *sport = dev_id;
	unsigned int rx, flg, ignored = 0;
	unsigned char ch = 0;
	//struct tty_port *port = &sport->port.state->port;
	struct circ_buf *circ =  &sport->Rx_circ_buf;
	while (imx_uart_readl(sport, USR2) & USR2_RDR) {
		u32 usr2;

		flg = TTY_NORMAL;
		//sport->port.icount.rx++;

		rx = imx_uart_readl(sport, URXD0);

		usr2 = imx_uart_readl(sport, USR2);
		if (usr2 & USR2_BRCD) {
			imx_uart_writel(sport, USR2_BRCD, USR2);
			//if (uart_handle_break(&sport->port))
				//continue;
		}

		//if (uart_handle_sysrq_char(&sport->port, (unsigned char)rx))
			//continue;

		if (unlikely(rx & URXD_ERR)) {
			if (rx & URXD_BRK)
			{
				//sport->port.icount.brk++;
			}
				
			else if (rx & URXD_PRERR)
			{
				//sport->port.icount.parity++;
			}
				
			else if (rx & URXD_FRMERR)
			{
				//sport->port.icount.frame++;
			}
				
			if (rx & URXD_OVRRUN)
			{
				//sport->port.icount.overrun++;
			}
				

			//if (rx & sport->port.ignore_status_mask) {
			if (rx & 0) {
				if (++ignored > 100)
					goto out;
				continue;
			}

			//rx &= (sport->port.read_status_mask | 0xFF);
			rx &=  0xFF;

			if (rx & URXD_BRK)
				flg = TTY_BREAK;
			else if (rx & URXD_PRERR)
				flg = TTY_PARITY;
			else if (rx & URXD_FRMERR)
				flg = TTY_FRAME;
			if (rx & URXD_OVRRUN)
				flg = TTY_OVERRUN;

#ifdef SUPPORT_SYSRQ
			sport->port.sysrq = 0;
#endif
		}

		//if (sport->port.ignore_status_mask & URXD_DUMMY_READ)
		if (0 & URXD_DUMMY_READ)
			goto out;
		//printk("rx = %02x,flg = %02x\n",rx,flg);
		//if (tty_insert_flip_char(port, rx, flg) == 0)
			//sport->port.icount.buf_overrun++;
		ch = rx & 0xff;
		
	 	*(circ->buf + circ->head) = ch;
		circ->head = (circ->head + 1) & (UART_CIRC_LENGTH - 1);
		//printk("%s() %d ch = %02x,circ->head = %d\n",__func__,__LINE__,ch,circ->head);
		imx_uart_enable_ms(sport);
		
	}

out:

	//tty_flip_buffer_push(port);

	return IRQ_HANDLED;
}






/**
 * @brief RX timeout timer callback
*/
void imx_uart_timeout(struct timer_list *t)
{
	struct imx_port *sport = from_timer(sport, t, timer);
	//unsigned long flags;
	//int i = 0;
	//if (sport->port.state) {
	if (sport) {
		//spin_lock_irqsave(&sport->lock, flags);
		
		//imx_uart_mctrl_check(sport);
		//spin_unlock_irqrestore(&sport->lock, flags);
		//mod_timer(&sport->timer, jiffies + MCTRL_TIMEOUT);
		//i = mod_timer(&sport->timer, jiffies + MCTRL_TIMEOUT);
		schedule_work(&sport->rx_work);
		sport->last_receive_time = jiffies;
		//printk("%s %d \n",__func__,__LINE__);
	}
}

/**
 * @brief keep-alive timer callback
*/
void imx_uart_keep_live_timeout(struct timer_list *t)
{
	struct imx_port *sport = from_timer(sport, t, keep_live_timer);
	unsigned long now = jiffies; // current timestamp
	if (sport) {
		//printk("%s %d \n",__func__,__LINE__);
		// newer hardware: read temperature once per second as heartbeat
        if(sport->hardware_version > P2_MB_HARDWARE_VERSION_SRTAT && (!sport->updata_mode))// IoT2.3 hardware starts at 101
        {
            Din_get_temperature();
        }
        // check whether more than 5 seconds passed  
		if (time_after(now, sport->last_receive_time + 5 * HZ)) {  
			// nothing received for 5 seconds: handle it  
			if(!sport->updata_mode){
                if(sport->hardware_version < P2_MB_HARDWARE_VERSION_SRTAT)// IoT2.3 hardware starts at 101
                {
                    Din_get_mcu_mode();
                }
				if (time_after(now, sport->last_receive_time + 7 * HZ)) {
					schedule_work(&sport->rst_work);
					printk("keep live failed mcu rst\n");
				}
			}
		}
		mod_timer(&sport->keep_live_timer, jiffies + 1*HZ);
	}
	
}


/**
 * @brief combined UART interrupt handler
 * @param  irq              IRQ number
 * @param  dev_id           device id
 * @return irqreturn_t 
 */
irqreturn_t imx_uart_int(int irq, void *dev_id)
{
	struct imx_port *sport = dev_id;
	unsigned int usr1, usr2, ucr1, ucr2, ucr3, ucr4;
	irqreturn_t ret = IRQ_NONE;

	spin_lock(&sport->lock);

	usr1 = imx_uart_readl(sport, USR1);
	usr2 = imx_uart_readl(sport, USR2);
	ucr1 = imx_uart_readl(sport, UCR1);
	ucr2 = imx_uart_readl(sport, UCR2);
	ucr3 = imx_uart_readl(sport, UCR3);
	ucr4 = imx_uart_readl(sport, UCR4);

	/*
	 * Even if a condition is true that can trigger an irq only handle it if
	 * the respective irq source is enabled. This prevents some undesired
	 * actions, for example if a character that sits in the RX FIFO and that
	 * should be fetched via DMA is tried to be fetched using PIO. Or the
	 * receiver is currently off and so reading from URXD0 results in an
	 * exception. So just mask the (raw) status bits for disabled irqs.
	 */
	if ((ucr1 & UCR1_RRDYEN) == 0)
		usr1 &= ~USR1_RRDY;
	if ((ucr2 & UCR2_ATEN) == 0)
		usr1 &= ~USR1_AGTIM;
	if ((ucr1 & UCR1_TRDYEN) == 0)
		usr1 &= ~USR1_TRDY;
	if ((ucr4 & UCR4_TCEN) == 0)
		usr2 &= ~USR2_TXDC;
	if ((ucr3 & UCR3_DTRDEN) == 0)
		usr1 &= ~USR1_DTRD;
	if ((ucr1 & UCR1_RTSDEN) == 0)
		usr1 &= ~USR1_RTSD;
	if ((ucr3 & UCR3_AWAKEN) == 0)
		usr1 &= ~USR1_AWAKE;
	if ((ucr4 & UCR4_OREN) == 0)
		usr2 &= ~USR2_ORE;

	if (usr1 & (USR1_RRDY | USR1_AGTIM)) {
		__imx_uart_rxint(irq, dev_id);
		ret = IRQ_HANDLED;
	}
	if ((usr1 & USR1_TRDY) || (usr2 & USR2_TXDC)) {
		imx_uart_transmit_buffer(sport);
		ret = IRQ_HANDLED;
	}
	if (usr1 & USR1_DTRD) {
		imx_uart_writel(sport, USR1_DTRD, USR1);

		//imx_uart_mctrl_check(sport);

		ret = IRQ_HANDLED;
	}

	if (usr1 & USR1_AWAKE) {
		imx_uart_writel(sport, USR1_AWAKE, USR1);
		ret = IRQ_HANDLED;
	}

	if (usr2 & USR2_ORE) {
		//sport->port.icount.overrun++;
		imx_uart_writel(sport, USR2_ORE, USR2);
		ret = IRQ_HANDLED;
	}

	spin_unlock(&sport->lock);
	return ret;
}





#define TXTL_DEFAULT 2 /* reset default */
#define RXTL_DEFAULT 1 /* reset default */
/**
 * @brief program UFCR (RX/TX trigger levels)
 * @param  sport            UART port object
 * @param  txwl             TX trigger level
 * @param  rxwl             RX trigger level
 */
static void imx_uart_setup_ufcr(struct imx_port *sport,
				unsigned char txwl, unsigned char rxwl)
{
	unsigned int val;

	/* set receiver / transmitter trigger level */
	val = imx_uart_readl(sport, UFCR) & (UFCR_RFDIV | UFCR_DCEDTE);
	val |= txwl << UFCR_TXTL_SHF | rxwl;
	imx_uart_writel(sport, val, UFCR);
}

/* half the RX buffer size */
#define CTSTL 16
/**
 * @brief configure the UART (startup)
 * @param  sport            UART port object
 * @return int 
 */
int imx_uart_startup(struct imx_port *sport)
{
	//struct imx_port *sport = (struct imx_port *)port;
	//struct tty_port *tty_port = &sport->port.state->port;
	int retval, i;
	unsigned long flags;
	u32 ucr1, ucr2, ucr4;
	//printk("%s() %d \n",__func__,__LINE__);
	/* some modem may need reset */
	// if (!tty_port_suspended(tty_port)) {
	// 	retval = device_reset(sport->port.dev);
	// 	if (retval && retval != -ENOENT)
	// 		return retval;
	// }
	//printk("%s() %d \n",__func__,__LINE__);
	retval = clk_prepare_enable(sport->clk_per);
	if (retval)
		return retval;

	//printk("%s() %d \n",__func__,__LINE__);
	retval = clk_prepare_enable(sport->clk_ipg);
	if (retval) {
		clk_disable_unprepare(sport->clk_per);
		return retval;
	}
	//printk("%s() %d \n",__func__,__LINE__);
	imx_uart_setup_ufcr(sport, TXTL_DEFAULT, RXTL_DEFAULT);

	/* disable the DREN bit (Data Ready interrupt enable) before
	 * requesting IRQs
	 */
	//printk("%s() %d \n",__func__,__LINE__);
	ucr4 = imx_uart_readl(sport, UCR4);
	//printk("%s() %d \n",__func__,__LINE__);
	/* set the trigger level for CTS */
	ucr4 &= ~(UCR4_CTSTL_MASK << UCR4_CTSTL_SHF);
	ucr4 |= CTSTL << UCR4_CTSTL_SHF;

	imx_uart_writel(sport, ucr4 & ~UCR4_DREN, UCR4);
	//printk("%s() %d &sport->lock = %p\n",__func__,__LINE__,&sport->lock);
	spin_lock_irqsave(&sport->lock, flags);
	//printk("%s() %d \n",__func__,__LINE__);


	/* Reset fifo's and state machines */
	i = 100;
	//printk("%s() %d \n",__func__,__LINE__);
	ucr2 = imx_uart_readl(sport, UCR2);
	ucr2 &= ~UCR2_SRST;
	imx_uart_writel(sport, ucr2, UCR2);
	//printk("%s() %d \n",__func__,__LINE__);
	while (!(imx_uart_readl(sport, UCR2) & UCR2_SRST) && (--i > 0))
		udelay(1);
	//printk("%s() %d \n",__func__,__LINE__);
	/*
	 * Finally, clear and enable interrupts
	 */
	imx_uart_writel(sport, USR1_RTSD | USR1_DTRD, USR1);
	imx_uart_writel(sport, USR2_ORE, USR2);
	//printk("%s() %d \n",__func__,__LINE__);
	ucr1 = imx_uart_readl(sport, UCR1) & ~UCR1_RRDYEN;
	ucr1 |= UCR1_UARTEN;

	//printk("%s() %d \n",__func__,__LINE__);
	imx_uart_writel(sport, ucr1, UCR1);

	ucr4 = imx_uart_readl(sport, UCR4) & ~UCR4_OREN;
	imx_uart_writel(sport, ucr4, UCR4);
	//printk("%s() %d \n",__func__,__LINE__);
	ucr2 = imx_uart_readl(sport, UCR2) & ~UCR2_ATEN;
	ucr2 |= (UCR2_RXEN | UCR2_TXEN);

	/*
	 * make sure the edge sensitive RTS-irq is disabled,
	 * we're using RTSD instead.
	 */
	if (!imx_uart_is_imx1(sport))
		ucr2 &= ~UCR2_RTSEN;
	imx_uart_writel(sport, ucr2, UCR2);
	//printk("%s() %d \n",__func__,__LINE__);
	if (!imx_uart_is_imx1(sport)) {
		u32 ucr3;

		ucr3 = imx_uart_readl(sport, UCR3);

		ucr3 |= UCR3_DTRDEN | UCR3_RI | UCR3_DCD;


		imx_uart_writel(sport, ucr3, UCR3);
	}
	//printk("%s() %d \n",__func__,__LINE__);
	/*
	 * Enable modem status interrupts
	 */
	//imx_uart_enable_ms(sport);
	//printk("%s() %d \n",__func__,__LINE__);

		//printk("%s() %d \n",__func__,__LINE__);
	ucr1 = imx_uart_readl(sport, UCR1);
	ucr1 |= UCR1_RRDYEN;
	imx_uart_writel(sport, ucr1, UCR1);

	ucr2 = imx_uart_readl(sport, UCR2);
	ucr2 |= UCR2_ATEN;
	imx_uart_writel(sport, ucr2, UCR2);
	
	//printk("%s() %d &sport->lock = %p\n",__func__,__LINE__,&sport->lock);
	spin_unlock_irqrestore(&sport->lock, flags);
	//printk("%s() %d \n",__func__,__LINE__);
	return 0;
}


/**
 *	uart_update_timeout - update per-port FIFO timeout.
 *	@port:  uart_port structure describing the port
 *	@cflag: termios cflag value
 *	@baud:  speed of the port
 *
 *	Set the port FIFO timeout value.  The @cflag value should
 *	reflect the actual hardware settings.
 */
void
imx_uart_update_timeout(struct imx_port *sport, unsigned int cflag,
		    unsigned int baud)
{
	unsigned int bits;

	/* byte size and parity */
	switch (cflag & CSIZE) {
	case CS5:
		bits = 7;
		break;
	case CS6:
		bits = 8;
		break;
	case CS7:
		bits = 9;
		break;
	default:
		bits = 10;
		break; /* CS8 */
	}

	if (cflag & CSTOPB)
		bits++;
	if (cflag & PARENB)
		bits++;

	/*
	 * The total number of bits to be transmitted in the fifo.
	 */
	bits = bits * sport->fifosize;

	/*
	 * Figure the timeout to send the above number of bits.
	 * Add .02 seconds of slop
	 */
	sport->timeout = (HZ * bits) / baud + HZ/50;
}


/* called with port.lock taken and irqs off */
/**
 * @brief stop RX
 * @param  sport            UART port object
 */
void imx_uart_stop_rx(struct imx_port *sport)
{
	u32 ucr1, ucr2, ucr4;
	ucr1 = imx_uart_readl(sport, UCR1);
	ucr2 = imx_uart_readl(sport, UCR2);
	ucr4 = imx_uart_readl(sport, UCR4);


	ucr1 &= ~UCR1_RRDYEN;
	ucr2 &= ~UCR2_ATEN;
	ucr4 &= ~UCR4_OREN;
	
	imx_uart_writel(sport, ucr1, UCR1);
	imx_uart_writel(sport, ucr4, UCR4);

	ucr2 &= ~UCR2_RXEN;
	imx_uart_writel(sport, ucr2, UCR2);
}

/**
 * @brief set the UART baud rate / clock
 * @param  sport            UART port object
 */
void imx_uart_set_clk(struct imx_port *sport)
{

	unsigned long flags;
	u32 ucr2, old_ucr2, ufcr;
	unsigned int baud, quot;
	//unsigned int old_csize = old ? old->c_cflag & CSIZE : CS8;
	unsigned long div;
	unsigned long num, denom, old_ubir, old_ubmr;
	uint64_t tdiv64;
	unsigned short c_cflag = 0x18b2;//0x8bd; 9600 8n1;   //0x18b2;//115200 8n1;
	printk("%s() %d sport->line = %d,imx_uart_ports[sport->line] = %p\n",__func__,__LINE__,sport->line,imx_uart_ports[sport->line]);
	// 115200 CS8 NO_RTSCTS
	
	/*
	 * Ask the core to calculate the divisor for us.
	 */
	baud = sport->baud;
	quot = DIV_ROUND_CLOSEST(sport->uartclk, 16 * baud);
	printk("%s() %d baud = %d, quot = %d,sport->uartclk = %d\n",__func__,__LINE__,baud,quot,sport->uartclk);
	spin_lock_irqsave(&sport->lock, flags);

	/*
	 * Read current UCR2 and save it for future use, then clear all the bits
	 * except those we will or may need to preserve.
	 */
	old_ucr2 = imx_uart_readl(sport, UCR2);
	ucr2 = old_ucr2 & (UCR2_TXEN | UCR2_RXEN | UCR2_ATEN | UCR2_CTS);

	ucr2 |= UCR2_SRST | UCR2_IRTS;

	//CSIZE = CS8;
	ucr2 |= UCR2_WS;


	//sport->port.read_status_mask = 0;
	
	/*
	 * Characters to ignore
	 */
	//sport->port.ignore_status_mask = 0;

		

	/*
	 * Update the per-port timeout.
	 */
	imx_uart_update_timeout(sport, c_cflag, baud);//0x18b2 -- 115200 8N1

	/* custom-baudrate handling */
	div = sport->uartclk / (baud * 16);
	if (baud == 38400 && quot != div)
		baud = sport->uartclk / (quot * 16);

	div = sport->uartclk / (baud * 16);
	if (div > 7)
		div = 7;
	if (!div)
		div = 1;

	rational_best_approximation(16 * div * baud, sport->uartclk,
		1 << 16, 1 << 16, &num, &denom);

	tdiv64 = sport->uartclk;
	tdiv64 *= num;
	do_div(tdiv64, denom * 16 * div);
	// tty_termios_encode_baud_rate(termios,
	// 			(speed_t)tdiv64, (speed_t)tdiv64);

	num -= 1;
	denom -= 1;

	ufcr = imx_uart_readl(sport, UFCR);
	ufcr = (ufcr & (~UFCR_RFDIV)) | UFCR_RFDIV_REG(div);
	imx_uart_writel(sport, ufcr, UFCR);

	/*
	 *  Two registers below should always be written both and in this
	 *  particular order. One consequence is that we need to check if any of
	 *  them changes and then update both. We do need the check for change
	 *  as even writing the same values seem to "restart"
	 *  transmission/receiving logic in the hardware, that leads to data
	 *  breakage even when rate doesn't in fact change. E.g., user switches
	 *  RTS/CTS handshake and suddenly gets broken bytes.
	 */
	old_ubir = imx_uart_readl(sport, UBIR);
	old_ubmr = imx_uart_readl(sport, UBMR);
	if (old_ubir != num || old_ubmr != denom) {
		imx_uart_writel(sport, num, UBIR);
		imx_uart_writel(sport, denom, UBMR);
	}

	if (!imx_uart_is_imx1(sport))
		imx_uart_writel(sport, sport->uartclk / div / 1000,
				IMX21_ONEMS);

	imx_uart_writel(sport, ucr2, UCR2);
	//printk("%s() %d ufcr = %x,num = %x,denom = %x\n",__func__,__LINE__,ufcr,num,denom);
	//if (UART_ENABLE_MS(&sport->port, c_cflag))
	//	imx_uart_enable_ms(sport);

	spin_unlock_irqrestore(&sport->lock, flags);
}


#ifdef CONFIG_OF
/*
 * This function returns 1 iff pdev isn't a device instatiated by dt, 0 iff it
 * could successfully get all information from dt or a negative errno.
 */
/**
 * @brief match the UART against the device tree
 * @param  sport            UART port object
 * @param  pdev             platform device
 */
int imx_uart_probe_dt(struct imx_port *sport,struct platform_device *pdev)
{
	struct device_node *np = pdev->dev.of_node;
	int ret;

	sport->devdata = of_device_get_match_data(&pdev->dev);
	if (!sport->devdata)
		/* no device tree device */
		return 1;

	ret = of_alias_get_id(np, "serial");
	if (ret < 0) {
		dev_err(&pdev->dev, "failed to get alias id, errno %d\n", ret);
		return ret;
	}
	sport->line = ret;


	return 0;
}
#else
static inline int imx_uart_probe_dt(struct imx_port *sport,
				    struct platform_device *pdev)
{
	return 1;
}
#endif

/**
 * @brief initialise a UART after a successful probe
 * @param  sport            UART port object
 * @param  pdev             platform device
 */
void imx_uart_probe_pdata(struct imx_port *sport,struct platform_device *pdev)
{
	struct imxuart_platform_data *pdata = dev_get_platdata(&pdev->dev);

	sport->line = pdev->id;
	sport->devdata = (struct imx_uart_data	*) pdev->id_entry->driver_data;

	if (!pdata)
		return;

}

/**
 * @brief initialise the UART registers
 * @param  sport            UART port object
 */
void imx_uart_reg_init(struct imx_port *sport)
{
    u32 ucr1;
	u32 ucr3;
	u32 ufcr;
    /* initialize shadow register values */
    sport->ucr1 = readl(sport->membase + UCR1);
	sport->ucr2 = readl(sport->membase + UCR2);
	sport->ucr3 = readl(sport->membase + UCR3);
	sport->ucr4 = readl(sport->membase + UCR4);
	sport->ufcr = readl(sport->membase + UFCR);
    /* Disable interrupts before requesting them */
	ucr1 = imx_uart_readl(sport, UCR1);
	ucr1 &= ~(UCR1_ADEN | UCR1_TRDYEN | UCR1_IDEN | UCR1_RRDYEN |
		 UCR1_TRDYEN | UCR1_RTSDEN);
	imx_uart_writel(sport, ucr1, UCR1);
	ucr3 = UCR3_DSR;
	ufcr = imx_uart_readl(sport, UFCR);
		if (ufcr & UFCR_DCEDTE)
			imx_uart_writel(sport, ufcr & ~UFCR_DCEDTE, UFCR);

		if (!imx_uart_is_imx1(sport))
			ucr3 |= IMX21_UCR3_RXDMUXSEL | UCR3_ADNIMP;

	imx_uart_writel(sport, ucr3, UCR3);
    
}