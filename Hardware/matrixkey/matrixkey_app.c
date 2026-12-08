//
// Created by Administrator on 2026/12/7.
//

#include "matrixkey_app.h"
#include <stdio.h>
#include <string.h>

#define MATRIXKEY_ENTER '\0'		//确认键、结束符
#define MATRIXKEY_BACKSPACE 0x3C        // '<' 退位键
#define MATRIXKEY_BAD '?'           //报错

//仅限1-9；超出的部分是特殊字符
//ascii码40-56部分

/**
  * @brief  将整形按键码转换成字符
  * @param  ch 转换后的字符
  * @retval pcf8574_sta_t
  */
pcf8574_sta_t MatrixKey_ReadChar(char *ch)
{
    uint8_t get_key=0;  //按键序号
    if(!PCF8574_Get_KeyNumber(&get_key))  //序号获取成功
    {
        *ch=get_key+'0';        //转换成ascii码
        return PCF8574_OK;
    }
    *ch='?';        //序号获取失败，ch赋值'？'表示错误
    return PCF8574_ERR;
}

/**
  * @brief 获取串口输入的密码
  * @param pwd 密码
  * @param pwd_len 密码长度
  * @retval pcf8574_sta_t
  * @note S1-S9映射1-9，S10映射0，S16映射‘#’，确认输入
  */
pcf8574_sta_t MatrixKey_ReadPwd(uint8_t *pwd, const uint8_t pwd_len)
{
    uint8_t get_key=0;      //按键
    uint8_t  map_num=0;     //按键映射
    pcf8574_sta_t rs_state=PCF8574_BUSY;		//返回状态
    static uint8_t rx_buf[MATRIXKEY_BUF_MAX]={0};   //密码缓冲
    static uint8_t cur_len=0;       //密码下标

    if(!PCF8574_Get_KeyNumber(&get_key))      //获取按键整形序号
    {
        map_num=MatrixKey_MapDigit(get_key);    //按键映射
        if (map_num==MATRIXKEY_BACKSPACE)
        {
            cur_len--;
            return PCF8574_OK;
        }
        if(map_num<='9' && map_num>='0')        //数字字符合法
        {
            rx_buf[cur_len]=map_num;             //将字符存入密码缓冲区
            printf("curlen=%d,map_num=%c\r\n",cur_len,map_num);
            if(cur_len>=pwd_len)            //密码超出长度范围
            {
                printf("pws out of length range.try again\r\n");
                rs_state= PCF8574_ERR;
            }
            rs_state = PCF8574_BUSY;
        }
        else if(map_num==MATRIXKEY_ENTER)   //结束符按下
        {

            printf("curlen=%d,map_num=%c\r\n",cur_len,map_num);
            if(cur_len==pwd_len)    //输入的密码符合长度
            {
                strncpy((char *)pwd, (const char *)rx_buf, pwd_len);   //转存密码
                pwd[pwd_len]='\0';  //添加字符串结束符
                rs_state = PCF8574_OK;
            }
            else
            {
                printf("wrong password. try again\r\n");
                rs_state= PCF8574_ERR;
            }

        }
        else    //非法字符
        {
            printf("illegal key. try again\r\n");
            rs_state= PCF8574_ERR;
        }
        cur_len++;  //密码长度+1
    }

    if(rs_state!= PCF8574_BUSY)            //密码接收完或密码错误
    {
        memset(rx_buf,0,sizeof(rx_buf));				//清空rx_buf缓冲区数据
        cur_len=0;
    }

    return rs_state;    //返还结果
}

/**
  * @brief  4*4矩阵转3*4密码锁按键映射。1-9，0，退位键、确认键
  * @param  key
  * @retval 按键映射符
  */
uint8_t MatrixKey_MapDigit(uint8_t key)
{
    switch (key)
    {
    case 1:
        return 1+'0';
    case 2:
        return 2+'0';
    case 3:
        return 3+'0';
    case 5:
        return 4+'0';
    case 6:
        return 5+'0';
    case 7:
        return 6+'0';
    case 9:
        return 7+'0';
    case 10:
        return 8+'0';
    case 11:
        return 9+'0';
    case 13:
        return MATRIXKEY_BACKSPACE;
    case 14:
        return 0+'0';
    case 15:
        return MATRIXKEY_ENTER;
    default:
        return MATRIXKEY_BAD;
    }
}
