//
// Created by Administrator on 2026/12/7.
//

#include "pcf8574_drv.h"
#include "usart_callback.h"
#include "i2c.h"
#include <stdint.h>
#include <stdio.h>

#define KEY_NONE 0xFFU




/*  P7  P6  P5  P4 | P3  P2  P1  P0  */
/*  R4  R3  R2  R1 | C4  C3  C2  C1  */
/*  行4 行3 行2  行1 | 列4 列3 列2  列1 */
/* E 1110 | D 1101 | B 1011 | 7 0111*/

static const uint8_t s_key_map[4][4] = {
    { 1U,  2U,  3U,  4U},
    { 5U,  6U,  7U,  8U},
    { 9U, 10U, 11U, 12U},
    {13U, 14U, 15U, 16U}
};



#define PCF8574_ADDR    (0x20U << 1)    //7 位地址 0x20，HAL 发送时左移 1 位
#define KEY_NONE 0xFFU                  //无效按键值
/**
  * @brief  空闲等待口线电平：列全部拉低(P0~P3=0)，行作输入上拉(P4~P7=1)
  * @note   任一键按下会把对应行拉低，便于 INT 检测；扫描时再逐列拉低定位
  */
#define KEY_IDLE_PORT_VAL     0xF0U

static volatile uint8_t s_pcf8574_int_flag = 0U;    //按键中断触发标志位，= 1：有按键中断待处理


void PCF8574_GPIO_EXIT_Callback()
{
    s_pcf8574_int_flag=1;
}
static HAL_StatusTypeDef PCF8574_WriteByte(uint8_t data)
{
    return HAL_I2C_Master_Transmit(&hi2c2,PCF8574_ADDR,&data,1,20);
}

static HAL_StatusTypeDef PCF8574_ReceiveByte(uint8_t *p_data)
{
    if (p_data==NULL)
        return HAL_ERROR;
    return HAL_I2C_Master_Receive(&hi2c2,PCF8574_ADDR,p_data,1,20);
}
HAL_StatusTypeDef PCF8574_Keypad_EnterInterruptMode(void)
{
    uint8_t port_val = 0U;
    if (PCF8574_WriteByte(KEY_IDLE_PORT_VAL)!=HAL_OK)
        return HAL_ERROR;
    if (PCF8574_ReceiveByte(&port_val)!=HAL_OK)
        return HAL_ERROR;
    s_pcf8574_int_flag = 0U;
    return HAL_OK;
}

static uint8_t PCF8574_ScanMatrix(void)
{
    uint8_t row = 0U;
    uint8_t col = 0U;
    uint8_t port_val = 0U;
    uint8_t detected_key = KEY_NONE;
    uint8_t out_val = 0U;

    for (col = 0U; col < 4U; col++)
    {
        out_val= (uint8_t)(0xFFU & ~(1U<<col));

        if (PCF8574_WriteByte(out_val)!=HAL_OK)
        {
            detected_key = KEY_NONE;
            break;
        }
        if (PCF8574_ReceiveByte(&port_val)!=HAL_OK)
        {
            detected_key = KEY_NONE;
            break;
        }

        for (row = 0U; row < 4U; row++)
        {
            if (((port_val & 1U<<(row+4U))==0))
            {
                detected_key=s_key_map[row][col];
                break;
            }
        }
        if (detected_key!=KEY_NONE)
            break;
    }
    (void)PCF8574_Keypad_EnterInterruptMode();

    return detected_key;
}

#define KEY_SCAN_PERIOD_MS 20U
#define KEY_DEBOUNCE_MS 20U
#define KEY_RELEASE_CONFIRM 2U
#define KEY_PRESS_LOCK_MS 180U
uint8_t PCF8574_Keypad_Receive(void)
{
    static uint8_t s_waiting_release = 0U;    /* 1：已上报，正在等松手 */
    static uint8_t s_release_cnt = 0U;        /* 连续扫到无键的次数 */
    static uint32_t s_last_scan_tick = 0U;    /* 上次实际执行扫描的 tick */
    static uint32_t s_lock_until = 0U;        /* 锁存截止时间，此前进不接受新键 */
    static uint8_t s_keypad_inited = 0U;             /* 0：未完成初始化；1：已初始化 */

    uint8_t curr_key = KEY_NONE; /* 本轮扫描结果 */
    uint8_t need_scan = 0U;      /* 1：本周期需要执行一次矩阵扫描 */
    uint32_t now;                /* 当前系统 tick */

    if (s_keypad_inited==0)
    {
        if (PCF8574_Keypad_EnterInterruptMode()!=HAL_OK)
            return KEY_NONE;
        s_keypad_inited=1;
        s_last_scan_tick=HAL_GetTick();
        return KEY_NONE;
    }

    now=HAL_GetTick();

    if (s_pcf8574_int_flag!=0)
        need_scan = 1U;

    if (HAL_GPIO_ReadPin(PCF8574_INT_GPIO_Port, PCF8574_INT_Pin)==GPIO_PIN_RESET)
        need_scan = 1U;

    if ((now-s_last_scan_tick)>=KEY_SCAN_PERIOD_MS)
        need_scan = 1U;

    if ( need_scan == 0)
        return KEY_NONE;

    if ((now-s_last_scan_tick)<KEY_DEBOUNCE_MS)
        return KEY_NONE;


    s_pcf8574_int_flag=0;
    s_last_scan_tick=now;
    curr_key = PCF8574_ScanMatrix();


    if (s_waiting_release!=0)
    {
        if (curr_key==KEY_NONE)
        {
            s_release_cnt++;
            if (s_release_cnt>=KEY_RELEASE_CONFIRM)
            {
                s_waiting_release=0;
                s_release_cnt=0;
            }
        }
        else
        {
            s_release_cnt=0;
        }
        return KEY_NONE;
    }

    if ((int32_t)now-s_lock_until<0)
        return KEY_NONE;

    if (curr_key==KEY_NONE)
        return KEY_NONE;


    s_waiting_release=1;
    s_lock_until=now+KEY_PRESS_LOCK_MS;
    return curr_key;
}

static s_Key3x4_t PCF8574_MapTo3x4(uint8_t raw_key)
{
    switch (raw_key)
    {
    case 1U:  return KEY34_1;
    case 2U:  return KEY34_2;
    case 3U:  return KEY34_3;

    case 5U:  return KEY34_4;
    case 6U:  return KEY34_5;
    case 7U:  return KEY34_6;

    case 9U:  return KEY34_7;
    case 10U: return KEY34_8;
    case 11U: return KEY34_9;

    case 13U: return KEY34_BACKSPACE;
    case 14U: return KEY34_0;
    case 15U: return KEY34_ENTER;

    default:  return KEY34_NONE;
    }
}

s_Key3x4_t PCF8574_Keypad3x4_Receive(void)
{
    uint8_t raw_key = PCF8574_Keypad_Receive();
    if (raw_key == KEY_NONE)
    {
        return KEY34_NONE;
    }
    return PCF8574_MapTo3x4(raw_key);
}
