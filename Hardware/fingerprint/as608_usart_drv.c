/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    as608_usart_drv.c
  * @brief   as608底层的对应答的中断接收+应答校验程序
  ******************************************************************************
  * @note	1.DMA接收是直接存入串口的句柄，也就是说，再次接收时就会覆盖先前的数据，
  * 		要及时进行转存，否则会丢失数据。
  * 		2.要在发送指令前就开启接收，否则会来不及接收应答。
  * 		开启后从机不会发送数据，所以不用担心会提前触发中断
  * @details 1.发送指令前先开启接收，指令发送完成，as608接收到指令然后返还应答，
  *			串口检测到有应答传入，触发中断，使用DMA搬运到应答缓存区，对接收到的应答进行转存。
  *			2.转存后，对标志位置位，标志接收完成，开始进行合法性校验，返还校验结果。
  *			3.校验仅校验包含包长的前9位，可添加对最后一位校验和的检验，或删减成仅校验包头和地址。
  ******************************************************************************
*/

#include "as608_usart_drv.h"
#include "usart.h"
#include "usart_callback.h"
#include <string.h>

volatile uint16_t as608_rx_len = 0;				//接收中断返回回来的接收字节长度
volatile as608_rx_sta_t as608_rx_sta;			//数据接收状态
static as608_frame_sta_t s_frame_sta;			//接收应答校准阶段的状态机状态
static uint16_t rx_len = 0;         			//包长度：包长至校验和直接的总字节数最小为3位字节


uint8_t as608_rx_buf[AS608_RX_BUF_MAX];		//应答接收缓存区
uint8_t as608_rx_frame[AS608_RX_BUF_MAX];	//应答缓存，防止校验时被覆盖

static uint32_t s_as608_addr=0xFFFFFFFF;	//as608默认地址


/**
  * @brief  启动数据接收
  * @param  None
  * @retval None
  */
void AS608_BeginRx(void)
{

	if(huart2.RxState!=HAL_UART_STATE_READY)	//上一条还没收完就发下一条时，先停掉接收，避免把旧应答当成新指令的结果
		(void)HAL_UART_AbortReceive(&huart2);

	as608_rx_sta = AS608_RX_IDLE;																												//使串口进入闲置状态，准备接收
	if(HAL_UARTEx_ReceiveToIdle_DMA(&huart2,as608_rx_buf,AS608_RX_BUF_MAX)!=HAL_OK)			//启动接收
		as608_rx_sta = AS608_RX_ERROR;
}

/**
  * @brief  重置应答缓存
  * @param  None
  * @retval None
  */
void AS608_ResetRx(void)
{
	uint32_t primask = __get_PRIMASK();											//关闭可关闭中断，防止重复改写标志位和状态位
	__disable_irq();

	memset(as608_rx_frame, 0, sizeof(as608_rx_frame));			//重置应答缓存

	if (!primask)																						//打开原有中断
		__enable_irq();
}
/**
  * @brief  应答合法性验证
  * @param  None
  * @retval as608_frame_sta_t 返回应答结果
  */
as608_frame_sta_t AS608_CheckFrame(void)
{

	if(as608_rx_frame[0]!=0xEF || as608_rx_frame[1]!=0x01)				//检查包头是否为0xEF01，[0:1]
	{
		AS608_ResetRx();
		s_frame_sta = AS608_FRAME_HEAD_ERR;
	}
	if(as608_rx_frame[2]!=(uint8_t)(s_as608_addr>>24) && 					//检查芯片地址是否为0xFFFFFFFF,[2:5]
		as608_rx_frame[3]!=(uint8_t)(s_as608_addr>>16) &&
		as608_rx_frame[4]!=(uint8_t)(s_as608_addr>>8) &&
		as608_rx_frame[5]!=(uint8_t)(s_as608_addr))
	{
		AS608_ResetRx();
		s_frame_sta = AS608_FRAME_ADDR_ERR;
	}

	if(as608_rx_frame[6]!=0x07)										//检查包标识是否为0x07,[6]
	{
		AS608_ResetRx();
		s_frame_sta = AS608_FRAME_PID_ERR;
	}

	rx_len=((uint16_t)as608_rx_frame[7]<<8)|as608_rx_frame[8];		//包长度：包长至校验和直接的总字节数[7:8]

	if(rx_len<3 || rx_len>(AS608_RX_BUF_MAX-2))					//检查包长度：包长至校验和直接的总字节数最小为3位字节，最大为AS608_RX_BUF_MAX-2
	{
		AS608_ResetRx();
		s_frame_sta = AS608_FRAME_LEN_ERR;
	}
	else
		s_frame_sta= AS608_FRAME_OK;
	return s_frame_sta ;
}




/**
  * @brief  IDLE回调函数，接收和转存接收到的数据，并返还接收到的数据长度
  * @param  Size 接收到的数据长度
  * @retval None
  */
void USART2_RxEventCallback(uint16_t Size)				//进入回调就说明接到了数据
{
	if(Size>0 && Size<AS608_RX_BUF_MAX)				//检查数据长度：数据长度大于0，小于AS608_RX_BUF_MAX
	{
		memcpy(as608_rx_frame,as608_rx_buf,Size);		//将接收到的数据复制到应答缓存区
		as608_rx_len=Size;							//将接收到的数据长度赋值给as608_rx_len
		as608_rx_sta=AS608_RX_DONE;					//将状态机状态赋值为AS608_RX_DONE
	}

}
/**
  * @brief  错误回调
  * @param  None
  * @retval None
  */
void USART2_ErrorCallback(void)
{
	as608_rx_sta = AS608_RX_ERROR;		//将状态机状态赋值为AS608_RX_ERROR
}
