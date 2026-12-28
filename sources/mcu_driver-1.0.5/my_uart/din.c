/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * mcu_driver - internal MCU protocol encoding and decoding
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 */
#include "din.h"
#include "mcu_drv.h"

/**
 * @brief XOR checksum
 * @param  buf              data buffer
 * @param  len              length
 * @return char XOR checksum result
 */
char STR_Calcxor(char *buf, char len)  // XOR checksum
{
    char xorval=0;
    unsigned char i;
    
    for(i=0;i<len;i++)
    {
        xorval^=buf[i];
    }
        
    return(xorval);
}

/**
 * @brief build a protocol packet
 * @param  cmd              cmd
 * @param  data             payload data
 * @param  length           length
 * @param  result           packed result
 * @return char 0 -> failure, 1 -> success
 */
char Din_data_packing(const char cmd,const char *data,const unsigned char length,char *result)
{
	//char buff[DIN_PACKET_MAX_SIZE] = {0};
	unsigned  int index = 0;
	unsigned char xor = 0;

	if(result == NULL)
	{
		return 0;
	}

	strcpy(result + index,"Din");
	index = index + 3 + 2;

	switch (cmd)
	{
		case DIN_CMD_SEND_LORA:
			result[index] = cmd;
			index++;
			result[index] = length;
			index++;
			memcpy(result + index, data, length);
			index += length;

		break;

		case DIN_CMD_SET_IO:
			result[index] = cmd;
			index++;
			result[index] = length;
			index++;
			memcpy(result + index, data, length);
			index += length;
		break;

		case DIN_CMD_GET_VERSION:
		case DIN_CMD_GOTO_UPDATA:
		case DIN_CMD_GET_STATUS:
		case DIN_CMD_SET_POWER_OFF:
		case DIN_CMD_GET_IO_STATUS:
		case DIN_CMD_GET_MCU_MODE:
        case DIN_CMD_GET_TEMPERATURE:
			result[index] = cmd;
			index++;
			result[index] = length;
			index++;
			if(length != 0 && data != NULL)
			{
				memcpy(result + index, data, length);
				index += length;
			}

		break;

	default:
		break;
	}
	result[3] = ((index+1) & 0xff00) >> 8;
	result[4] = (index+1) & 0x00ff;
	xor = STR_Calcxor(result,index);
	result[index] = xor;
	index ++;
	
	
	return index;
}

/**
 * @brief LoRa pass-through
 * @param  data             data to send
 * @param  length           length
 * @return char number of bytes sent
 */
char Din_send_lora(const char *data,const char length)
{
	char ret;
	char result[UART_CIRC_LENGTH];
	unsigned char send_length = 0;
	send_length = Din_data_packing(DIN_CMD_SEND_LORA,data,length,result);
	ret = uart_send(result,send_length);
	return ret;
}

/**
 * @brief set an IO level
 * @param  IO               IO
 * @param  value            level to set
 * @return char number of bytes sent
 */
char Din_set_io(const char IO,const char value)
{
	char ret;
	char result[UART_CIRC_LENGTH];
	unsigned char send_length = 0;
	char data[2] = {IO,value};
	send_length = Din_data_packing(DIN_CMD_SET_IO,data,sizeof(data),result);
	ret = uart_send(result,send_length);
	return ret;
}

/**
 * @brief request the MCU version
 * @return char number of bytes sent
 */
char Din_get_version(void)
{
	char ret;
	char result[UART_CIRC_LENGTH];
	unsigned char send_length = 0;
	//char data[2] = {0xff,0xff};
	send_length = Din_data_packing(DIN_CMD_GET_VERSION,NULL,0,result);
	//send_length = Din_data_packing(DIN_CMD_GET_VERSION,data,sizeof(data),result);
	ret = uart_send(result,send_length);
	return ret;
}


/**
 * @brief request the MCU temperature
 * @return char number of bytes sent
 */
char Din_get_temperature(void)
{
	char ret;
	char result[UART_CIRC_LENGTH];
	unsigned char send_length = 0;
	//char data[2] = {0xff,0xff};
	send_length = Din_data_packing(DIN_CMD_GET_TEMPERATURE,NULL,0,result);
	//send_length = Din_data_packing(DIN_CMD_GET_VERSION,data,sizeof(data),result);
	ret = uart_send(result,send_length);
	return ret;
}

/**
 * @brief request the MCU running state (boot/app)
 * @return char number of bytes sent
 */
char Din_get_mcu_mode(void)
{
	char ret;
	char result[UART_CIRC_LENGTH];
	unsigned char send_length = 0;
	//char data[2] = {0xff,0xff};
	send_length = Din_data_packing(DIN_CMD_GET_MCU_MODE,NULL,0,result);
	//send_length = Din_data_packing(DIN_CMD_GET_VERSION,data,sizeof(data),result);
	ret = uart_send(result,send_length);
	return ret;
}


/**
 * @brief request the MCU power status
 * @return char number of bytes sent
 */
char Din_get_status(void)
{
	char ret;
	char result[UART_CIRC_LENGTH];
	unsigned char send_length = 0;
	//char data[2] = {0xff,0xff};
	send_length = Din_data_packing(DIN_CMD_GET_STATUS,NULL,0,result);
	ret = uart_send(result,send_length);
	return ret;
}


/**
 * @brief request IO status
 * @return char number of bytes sent
 */


/**
 * @brief request IO status
 * @param  io   IO mask; 0xff queries all IOs
 * @return char number of bytes sent 
 */
char Din_get_IO_status(char io)
{
	char ret;
	char result[UART_CIRC_LENGTH];
	unsigned char send_length = 0;
	char data[1] = {io};
	send_length = Din_data_packing(DIN_CMD_GET_IO_STATUS,data,sizeof(data),result);
	ret = uart_send(result,send_length);
	return ret;
}

/**
 * @brief tell the MCU to enter firmware update mode
 * @return char 
 */
char Din_updata_mode(void)
{
	char ret;
	char result[UART_CIRC_LENGTH];
	unsigned char send_length = 0;
	send_length = Din_data_packing(DIN_CMD_GOTO_UPDATA,NULL,0,result);
	ret = uart_send(result,send_length);
	return ret;
}

/**
 * @brief tell the MCU it may power off the supply
 * @return char 
 */
char Din_poweroff(void)
{
	char ret;
	char result[UART_CIRC_LENGTH];
	unsigned char send_length = 0;
	send_length = Din_data_packing(DIN_CMD_SET_POWER_OFF,NULL,0,result);
	ret = uart_send(result,send_length);
	return ret;
}


char Din_recv_io_status(char mask,char status)
{
    struct imx_port *sport = imx_uart_ports[current_port];
	
	switch (mask)
	{
	case MCU_EV_RED_IO:
		/* code */
		sport ->ev_red_status = !!status;
		break;

	case MCU_EV_GREEN_IO:
		sport->ev_green_status = !!status;
		/* code */
		break;

	case MCU_INVERTER_1_IO:
		sport-> inverter_1_status = !!status;
		/* code */
		break;

	case MCU_INVERTER_2_IO:
		sport-> inverter_2_status = !!status;
		/* code */
		break;

	case MCU_INVERTER_3_IO:
		sport-> inverter_3_status = !!status;
		/* code */
		break;

	case MCU_CON_PWREN_IO:
		sport-> con_power_status = !!status;
		/* code */
		break;

	case MCU_IOT_PWREN_IO:
		sport-> mcu_pwr_status = !!status;
		/* code */
		break;

	case MCU_BATT_CHRG_IO:
		sport-> mcu_batt_charge_status = !!status;
		/* code */
		break;
	
	case MCU_DC_DET_IO:
		sport-> mcu_batt_dc_input = !!status;
		/* code */
		break;

	default:
		break;
	}
	printk("mask = %d , status = %d\n", mask,!!status);
	return 0;
}

/**
 * @brief parse the battery status reported by the MCU
 * @param  batt_per         MCU battery percentage
 * @param  charge           MCU charging state
 * @param  dc_input         DC input state
 * @return char 
 */
char Din_recv_io_batt_status(unsigned char batt_per,unsigned char charge,unsigned char dc_input,unsigned char pwr_status,unsigned char con_power_status)
{
    struct imx_port *sport = imx_uart_ports[current_port];
	sport-> mcu_batt_per = batt_per;
	sport-> mcu_batt_charge_status = charge;
	sport-> mcu_batt_dc_input = dc_input;

	sport-> mcu_pwr_status = pwr_status;
	sport-> con_power_status = con_power_status;
	printk("batt_per = %d,charge = %d,dc_input = %d, pwr_status = %d,con_power_status = %d\n",batt_per,charge,dc_input,pwr_status,con_power_status);
	return 0;
}

/**
 * @brief parse the power supply status reported by the MCU
 * @param  batt_per      power supply status
 * @return char 
 */
char Din_recv_io_pwr_status(unsigned char pwr)
{
    struct imx_port *sport = imx_uart_ports[current_port];
	sport-> mcu_pwr_status = pwr;
	return 0;
}

/**
 * @brief parse the reported MCU version x.y.z
 * @param  version_1        x field
 * @param  version_2        y field
 * @param  version_3        z field
 * @param  version_hardware   hardware version field
 * @param  inverter_factory_type    inverter vendor/model
 * @return char 
 */
char Din_recv_mcu_version(char version_1,char version_2,char version_3,char version_hardware,char inverter_factory_type)
{
    struct imx_port *sport = imx_uart_ports[current_port];
	sprintf(sport->version_str,"%d.%d.%d",version_1,version_2,version_3);
	sport->hardware_version = version_hardware;
	if(inverter_factory_type == 0){
		strncpy(sport->inverter_factory_str,"HS",INVERTER_FACTORY_STR_MAX);
	}else if(inverter_factory_type == 1){
		strncpy(sport->inverter_factory_str,"BST",INVERTER_FACTORY_STR_MAX);
	}
	//printk("mcu_version = %s, hardware_version = %d\n",sport->version_str,sport->hardware_version);
	return 0;
}

/**
 * @brief parse the reported MCU mode
 * @param  mcu_mode_str        mcu mode   app/boot
 * @param  length        length
 * @return char 
 */
char Din_recv_mcu_mode(char* mcu_mode_str,char length)
{
    struct imx_port *sport = imx_uart_ports[current_port];
	memset(sport->mcu_mode_str,0,sizeof(sport->mcu_mode_str));
	strncpy(sport->mcu_mode_str,mcu_mode_str,length);
	//sport->mcu_mode_str[length] = 0;
	//printk("mcu_mode[%d] = %s\n",length,sport->mcu_mode_str);
	return 0;
}


/**
 * @brief parse the reported temperature
 * @param  mcu_mode_str        mcu mode   app/boot
 * @param  length        length
 * @return char 
 */
char Din_recv_mcu_temperature(char* mcu_temp,char length)
{
    struct imx_port *sport = imx_uart_ports[current_port];
    memcpy(&sport->temperature,mcu_temp,2);
	//sport->mcu_mode_str[length] = 0;
	//printk("mcu_mode[%d] = %x\n",length,sport->temperature);
	return 0;
}


/**
 * @brief parse an incoming LoRa pass-through packet and queue it in the RX fifo
 * @param  payload          LoRa payload
 * @param  size             length
 * @param  rssi             RSSI value
 * @param  snr              SNR value
 * @return char 
 */
static char Din_lora_packet_fifo_in(char *payload,int size,char rssi, char snr)
{
	struct imx_port *sport = imx_uart_ports[current_port];
	char packet_buf[DIN_PACKET_LENGTH] = {0xff};
	mutex_lock(&(sport->buf_lock));
	if((size > 0)&&(sport->rx_buflen < RX_FIFO_SIZE)&&(size <= DIN_PACKET_LENGTH - 3))
	{

		memcpy(packet_buf,payload,size);
		packet_buf[size] = (int8_t)rssi;
		packet_buf[size+1] = (int8_t)snr;
		packet_buf[DIN_PACKET_LENGTH - 1] = (int8_t)size;

		if(kfifo_in(&sport->rx_fifo,packet_buf,DIN_PACKET_LENGTH))
		{
			sport->rx_buflen += DIN_PACKET_LENGTH;
		}
		else
		{
			dev_err(sport->dev,"kfifo_in fail,fifo is full\n");
			mutex_unlock(&(sport->buf_lock));
			return 0;
		}

	}
	else
	{
		mutex_unlock(&(sport->buf_lock));
		return 0;
	}
	//dump_hex(lrdata->rx_buf,lrdata->rx_buflen);
	mutex_unlock(&(sport->buf_lock));

	return size;
}

/**
 * @brief parse the internal MCU protocol
 * @param  data             raw received data
 * @param  data_length      data length
 * @return int 
 */
int Din_data_analysis(char *data,int data_length)
{
	int ret = 0;
	int Din_cmd_index = 0;
	int Din_packet_length = 0;
	char Din_xor = 0;
	char Din_cmd = 0;
	char Din_data_size = 0;
	static char Din_head_flag = 0;
	int i = 0;
	while(data_length >= 8)
	{
		//printk("%s %d \n",__func__,__LINE__);
		if(Din_head_flag == 0)
		{
			//printk("%s %d \n",__func__,__LINE__);
			//find Din header
			for(i = 0; i < data_length - 2; i++)
			{
				//printk("%s %d \n",__func__,__LINE__);
				if((data[i] == 0x44) && (data[i+1] == 0x69) && (data[i+2] == 0x6e))
				{
					//printk("%s %d Din_head_flag =%d\n",__func__,__LINE__,Din_head_flag);
					//Din_header_index = i;
					if(i > 0)
					{
						memmove(data,data+i,data_length - i);
						printk("%s %d memmove =%d\n",__func__,__LINE__,i);
					}
					Din_head_flag = 1;
					break;
				}
			}

			data_length = data_length - i;
			//printk("%s %d data_length = %d\n",__func__,__LINE__,data_length);
		}

		if(Din_head_flag == 1 )
		{
			if(data_length >= 5 && Din_packet_length == 0)
			{
				//get Din packet length
				Din_packet_length = (data[3] <<8) + data[4];
				//printk("Din_packet_length = %d\n",Din_packet_length);
				if(Din_packet_length == 0)//error
				{
					data_length = data_length - 3;	
					Din_packet_length = 0;
					Din_head_flag = 0;
					Din_data_size = 0;
					Din_cmd_index = 0;
					memmove(data,data+3,data_length);
					Din_head_flag = 0;
					continue;
				}
			}

			if(Din_packet_length != 0)
			{
				//printk("%s %d \n",__func__,__LINE__);
				if(data_length >= Din_packet_length) 
				{
					//printk("%s %d \n",__func__,__LINE__);
					Din_xor = data[Din_packet_length- 1];
					if(Din_xor == STR_Calcxor((unsigned char*)data,Din_packet_length - 1))
					{
						Din_cmd_index = 5;
						while(Din_cmd_index < Din_packet_length-1)
						{
							Din_cmd = data[Din_cmd_index];
							Din_data_size = data[Din_cmd_index + 1];
							//printk("%s %d Din_cmd = 0x%02x Din_data_size =%d\n",__func__,__LINE__,Din_cmd,Din_data_size);
							switch (Din_cmd)
							{
								case DIN_CMD_SEND_LORA:

								break;

								case DIN_CMD_REC_LORA:
								//printk("%s %d data = %d Din_data_size =%d,rssi = %d,snr = %d\n",__func__,__LINE__,data[2 + Din_cmd_index],Din_data_size - 2,(signed char)*(data+ Din_cmd_index + 2),*(test_buf+ Din_cmd_index + 3));
									Din_lora_packet_fifo_in(data+ Din_cmd_index + 4,Din_data_size -2 ,*(data+ Din_cmd_index + 2),*(data+ Din_cmd_index + 3));
								break;

								case DIN_CMD_REPORT_POWER_OFF:
									Din_recv_io_pwr_status(0);
									send_signal_to_user();
								break;


								case DIN_CMD_REPORT_STATUS:
									Din_recv_io_batt_status(*(data+ Din_cmd_index + 2),*(data+ Din_cmd_index + 3),*(data+ Din_cmd_index + 4),*(data+ Din_cmd_index + 5),*(data+ Din_cmd_index + 6));
								break;
								case DIN_CMD_REPORT_VERSION:
									if(Din_data_size == 3){
										Din_recv_mcu_version(*(data+ Din_cmd_index + 2),*(data+ Din_cmd_index + 3),*(data+ Din_cmd_index + 4),0,0);
									}else if(Din_data_size == 4){
										Din_recv_mcu_version(*(data+ Din_cmd_index + 2),*(data+ Din_cmd_index + 3),*(data+ Din_cmd_index + 4),*(data+ Din_cmd_index + 5),0);
									}else if(Din_data_size == 5){
										Din_recv_mcu_version(*(data+ Din_cmd_index + 2),*(data+ Din_cmd_index + 3),*(data+ Din_cmd_index + 4),*(data+ Din_cmd_index + 5),*(data+ Din_cmd_index + 6));
									}
									
								break;

								case DIN_CMD_REPORT_IO_STATUS:
									for(i = 0;i<Din_data_size;i = i +2){
										Din_recv_io_status(*(data+ Din_cmd_index + 2 + i),*(data+ Din_cmd_index + 3 + i));
									}
								break;

								case DIN_CMD_REPORT_MCU_MODE:
									Din_recv_mcu_mode((data+ Din_cmd_index + 2),Din_data_size);
								break;
                                case DIN_CMD_REPORT_TEMPERATURE:
									Din_recv_mcu_temperature((data+ Din_cmd_index + 2),Din_data_size);
								break;
							default:
								break;
							}
							Din_cmd_index = Din_cmd_index + 2 + Din_data_size; 
							//printk("%s %d Din_cmd_index =%d\n",__func__,__LINE__,Din_cmd_index);
						}
						data_length = data_length - Din_packet_length;
						memmove(data,data+Din_packet_length,data_length);
						Din_packet_length = 0;
						Din_head_flag = 0;
						Din_data_size = 0;
						Din_cmd_index = 0;
					}
					else
					{
						//Din_header_index = 0;
						data_length = data_length - Din_packet_length;
						memmove(data,data+Din_packet_length,data_length);
						Din_packet_length = 0;
						Din_head_flag = 0;
						Din_data_size = 0;
						Din_cmd_index = 0;
						printk("%s %d Din_xor= %02x\n",__func__,__LINE__,Din_xor);
					}
						
				}
				else
				{
					printk("%s %d no enough\n",__func__,__LINE__);
					break;
				}

			}
		}
		else
		{
			printk("%s %d do not find header\n",__func__,__LINE__);
			//data_length = 0;
			//Din_packet_length = 0;
		}
	}

	ret = Din_packet_length;
	return ret;

}