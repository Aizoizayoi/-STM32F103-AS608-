//
// Created by Administrator on 2026/12/2.
//
//
// Created by Administrator on 2026/12/1.
#include "ch340_drv.h"
#include "usart.h"
#include "usart_callback.h"

#include <stdio.h>

static volatile uint8_t rx_ifdone = 0;
static volatile uint16_t rx_len = 0;
static uint8_t rx_buf[CH340_RX_SIZE];
static uint8_t rx_buf_armed = 0;



static uint8_t Ch340_IsPrintable(const uint8_t *String, uint16_t len)
{
	uint16_t i;                                                                                // 当前检查的字节下标

	for (i = 0; i < len; i++)                                                                  // 只检查收到的字节，不检查结束符
	{
		if (String[i] < 0x20U || String[i] > 0x7EU)                                            // 小于空格或大于 '~' 都不可打印
			return 1U;                                                                         // 发现非法字符，停止检查
	}
	return 0U;                                                                                 // 这一段字节全部可打印
}

/**
  * @brief  接收字符串并进行预处理
  * @param  ReceiveString：串口接收到的字符串
  * @param  ReceiveSize：串口接收到的字符串长度(不包含结束符)
  * 	@retval CH340_RX_OK 接收成功； CH340_RX_ERR 接收失败； CH340_RX_NO_DATA 无接收，空闲状态
  */
ch340_rxsta_t CH340_ReadStr(uint8_t *ReceiveString, uint16_t ReceiveSize)
{
	ch340_rxsta_t ReadStr_status;
	uint16_t i;

	if (ReceiveString == NULL || ReceiveSize < 2U)
		return CH340_RX_ERR;

	/* 一帧已经进了内部缓冲区。调用方每次传入的数组可能不同，不能让 HAL 直接写调用方的数组。 */
	if (rx_ifdone == 1U)
	{
		if (rx_buf_armed == 0U)
		{
			rx_ifdone = 0U;
			rx_len = 0U;
		}
		else
		{
			ReadStr_status = CH340_PreProcess(rx_buf, ReceiveSize);
			rx_ifdone = 0U;
			rx_buf_armed = 0U;
			if (ReadStr_status == CH340_RX_OK)
			{
				for (i = 0; i <= rx_len && i < ReceiveSize; i++)
					ReceiveString[i] = rx_buf[i];
			}
			return ReadStr_status;
		}
	}

	/* 正在接收的不是内部缓冲区时，这一帧会写进上一个菜单的数组，必须停掉重开 */
	if (huart1.RxState == HAL_UART_STATE_BUSY_RX)
	{
		if (rx_buf_armed != 0U)
			return CH340_RX_NO_DATA;

		(void)HAL_UART_AbortReceive(&huart1);
		rx_ifdone = 0U;
		rx_len = 0U;
	}

	if (huart1.RxState == HAL_UART_STATE_READY &&
		(__HAL_UART_GET_FLAG(&huart1, UART_FLAG_ORE) == SET))
	{
		__HAL_UART_CLEAR_OREFLAG(&huart1);
	}

	if (HAL_UARTEx_ReceiveToIdle_IT(&huart1, rx_buf, (uint16_t)(CH340_RX_SIZE - 1U)) != HAL_OK)
		return CH340_RX_ERR;

	rx_buf_armed = 1U;
	return CH340_RX_NO_DATA;
}


/**
  * @brief  将串口接收到的字符串转换为数字
  * @param  ReceiveString：串口接收到的字符串
  * @param  ReceiveSize：串口接收到的字符串长度
  * 	@retval CH340_RX_OK 转换成功； CH340_RX_ERR 转换失败； CH340_RX_NO_DATA 无接收，空闲状态
  */
ch340_rxsta_t CH340_PreProcess(uint8_t *String,uint16_t Size)
{
	ch340_rxsta_t PreProcess_status=CH340_RX_OK;
	for(uint16_t i=0;i<rx_len;i++)
	{
		if(String[i]=='\r' || String[i]=='\n')
		{
			rx_len=i;
			break;
		}

	}
	if(rx_len == 0 || String[0] == '\r' || String[0] == '\n')
	{
		PreProcess_status=CH340_RX_ERR;
	}
	else if(rx_len >= CH340_RX_SIZE || rx_len >= Size)
	{
		PreProcess_status=CH340_RX_OVERFLOW;
	}

	else if(Ch340_IsPrintable(String,rx_len)!=0)
	{
		PreProcess_status=CH340_RX_ILLEGAL;
	}

	else{
		PreProcess_status=CH340_RX_OK;
		String[rx_len]='\0';
	}
     return PreProcess_status;                                                                   // 返回接收状态
}

void USART1_RxEventCallback(uint16_t Size)
{
	rx_len=Size;
	rx_ifdone=1;
}

void USART1_ErrorCallback()
{
	rx_len=0;
	rx_ifdone=1;
}

/**
* @brief  把 printf 的一个字符送到 USART1
* @note   GCC / newlib-nano 的 printf 走 _write() -> __io_putchar()。
*         只实现 fputc 时，链接器会把这次调用换成空操作，串口没有任何输出。
*/
int __io_putchar(int ch)
{
	uint8_t c = (uint8_t)ch;

	HAL_UART_Transmit(&huart1, &c, 1, HAL_MAX_DELAY);
	return ch;
}

/**
* @brief  Keil 微库使用的 printf 重定向，转给 __io_putchar
*/
int fputc(int ch, FILE *f)
{
	(void)f;
	return __io_putchar(ch);
}
