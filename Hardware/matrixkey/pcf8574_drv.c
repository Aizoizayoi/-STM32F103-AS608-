//
// Created by Administrator on 2026/12/7.
//

#include "pcf8574_drv.h"
#include "usart_callback.h"
#include "i2c.h"

static uint8_t g_pcf8574_int_flag = 0;      //INT中断触发标志位
static uint8_t PCF8574_KeyIndex(uint8_t rx);        //按键映射

pcf8574_sta_t PCF8574_Get_KeyAck(uint8_t *key_byte)
{
    uint8_t line[4] = {0xFE, 0xFD, 0xFB, 0xF7};     //激活列的指令
    uint8_t key_ack = 0xFF; //接收读取到的按键信息

    for(uint8_t i=0;i<4;i++)
    {
        if(HAL_I2C_Master_Transmit(&hi2c2, PCF8574_ADDR, &line[i], 1, 10)==HAL_OK &&
             HAL_I2C_Master_Receive(&hi2c2, PCF8574_ADDR, &key_ack, 1, 10)==HAL_OK)
        {
            if((key_ack & 0xF0) !=0xF0)     //高4位不为F则说明有按键按下
            {
                *key_byte=key_ack;
                return PCF8574_OK;
            }
        }
    }
    return PCF8574_ERR;
}

/**
  * @brief  按键读取，并将映射的按键序号传递回去
  * @param  key 按键的序号
  * @retval pcf8574_sta_t
  */
pcf8574_sta_t PCF8574_Get_KeyNumber(uint8_t *key)
{
    static uint8_t key_held = 0;      // 0: 未按下, 1: 正在按住未松手

    uint8_t key_ack = 0xFF; //接收读取到的按键信息
    uint8_t init=0xF0;      //用于初始化列，按键按下就会拉低电平，然后触发引脚电平变化，所以关闭列要初始化为低电平
    uint8_t cur_key= 0xFF;      //映射后的按键序号

    if(g_pcf8574_int_flag==0)   //标志位未置位，未收到按键的数据
        return PCF8574_BUSY;
    g_pcf8574_int_flag=0;       //重置中断接收标志位，接收按键应答

    if (PCF8574_Get_KeyAck(&key_ack)==PCF8574_OK)       //按键按下，接收到应答
    {
        cur_key=PCF8574_KeyIndex(key_ack);              //获取应答
        HAL_I2C_Master_Transmit(&hi2c2, PCF8574_ADDR, &init, 1, 100);   //初始化串口
    }

    if(cur_key!=0xFF)       //得到按键映射若为合法数字
    {
        if(!key_held)       //初次按下按键
        {
            key_held=1;     //置标志位，按键已按下
            *key=cur_key;   //传递按键映射序号
            return PCF8574_OK;
        }
    }
    key_held=0;
    return PCF8574_ERR;
}

/**
  * @brief  按键按下，INT发送低电平触发中断，触发中断标志位
  */
void PCF8574_GPIO_EXIT_Callback()
{
    g_pcf8574_int_flag = 1;//中断标志位
}

uint8_t Get_pcf8574_int_flag(void)
{
    return g_pcf8574_int_flag;
}
void Set_pcf8574_int_flag(uint8_t arm)
{
    g_pcf8574_int_flag = arm;
}

/**
  * @brief  按键数字映射
  * @param  rx 按键按下后串口接收的数据
  * @retval key 按键对应的整形数字
  * @note 接收到的字节，高4位是行，低4位是列。行序为4321，列序为1234.比如 0x7E=0111 1110，即4行4列，第16个按键
  */
static uint8_t PCF8574_KeyIndex(const uint8_t rx)
{
    static const uint8_t row_codes[] = {0xE, 0xD, 0xB, 0x7};    //1行、2行、3行、4行
    static const uint8_t col_codes[] = {0x7, 0xB, 0xD, 0xE};    //1列、2列、3列、4列
    uint8_t row;
    uint8_t col;

    for (row = 0; row < 4 && row_codes[row] != (rx >> 4); row++)        //比对成功后row即为第n-1行
    {
    }
    for (col = 0; col < 4 && col_codes[col] != (rx & 0x0F); col++)      //比对成功后col即为第n-1列
    {
    }

    if (row == 4 || col == 4)   //超出范围
        return 0xFF;

    return row * 4 + col + 1;       // 序列=4*（行-1）+列
}
