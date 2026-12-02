//
// Created by Administrator on 2026/12/1.
//

#ifndef CUBEMX_TEMP_AS608_USART_DRV_H
#define CUBEMX_TEMP_AS608_USART_DRV_H
#include <stdint.h>


#define AS608_RX_BUF_MAX    1024U				//as608应答最大长度

/* 应答校验状态 */
typedef enum
{
    AS608_FRAME_OK       = 0x00,		//应答正确
    AS608_FRAME_HEAD_ERR = 0x01,		//包头错误
    AS608_FRAME_ADDR_ERR = 0x02,		//接收地址错误
    AS608_FRAME_PID_ERR  = 0x03,		//包标识错误
    AS608_FRAME_LEN_ERR  = 0x04,		//包长度异常
    AS608_FRAME_ERR      = 0x05			//其他错误
} as608_frame_sta_t;

/* as608接收状态 */
typedef enum
{
    AS608_RX_IDLE  = 0x00,		//无接收，空闲中
    AS608_RX_DONE  = 0x01,		//接收完成
    AS608_RX_ERROR = 0x02			//接收异常
} as608_rx_sta_t;

extern uint8_t as608_rx_frame[AS608_RX_BUF_MAX];			//应答缓存，防止校验时被覆盖
extern uint8_t as608_rx_buf[AS608_RX_BUF_MAX];				//应答接收
extern volatile as608_rx_sta_t as608_rx_sta;					//函数执行结果

as608_frame_sta_t AS608_CheckFrame(void);						//应答检查
void AS608_BeginRx(void);														//开始接收
void AS608_ResetRx(void);														//重置应答缓存

#endif //CUBEMX_TEMP_AS608_USART_DRV_H
