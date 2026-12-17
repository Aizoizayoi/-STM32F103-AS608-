//
// Created by Administrator on 2026/12/1.
//

#ifndef CUBEMX_TEMP_CH340_DRV_H
#define CUBEMX_TEMP_CH340_DRV_H

#include <stdint.h>

#define CH340_RX_MAX        127U                    //CH340最大接收接收字符数
#define CH340_RX_SIZE       (CH340_RX_MAX + 1U)     //CH340接收缓存最大大小，多1位给'\0'
#define CH340_RX_TIMEOUT_MS 30000U                  //串口接收超时时长

typedef enum        //CH340接收状态
{
    CH340_RX_OK = 0x00U,       /* 收到一帧可打印字符串 */
    CH340_RX_ERR,              /* 参数无效、启动失败，或去掉换行后为空 */
    CH340_RX_OVERFLOW,         /* 硬件溢出，或本帧已塞满 */
    CH340_RX_ILLEGAL,          /* 含不可打印字符 */
    CH340_RX_NO_DATA,          /* 这一轮还没有新的一帧 */
    CH340_RX_TIMEOUT,          /* 超时仍无数据，接收已关闭 */
} ch340_rxsta_t;

ch340_rxsta_t CH340_ReadStr(uint8_t *ReceiveString, uint16_t ReceiveSize);
ch340_rxsta_t CH340_PreProcess(uint8_t *String, uint16_t Size);

#endif //CUBEMX_TEMP_CH340_DRV_H
