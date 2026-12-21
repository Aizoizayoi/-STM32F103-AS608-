/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    lock_app.c
  * @brief   Smart lock application layer.
  *          Covering menu selection, fingerprint unlock, and passcode unlock.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 AizoIzayoi.
  * All rights reserved.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

#include "stm32f1xx_hal.h"
#include <stdio.h>
#include <string.h>
//#include <sys/stat.h>

#include "ch340_drv.h"
#include "fingerprint_app.h"
#include "matrixkey_app.h"
#include "lock_app.h"

#define RETRY_TIME 5U           //指纹、密码开锁重试次数
 #define LOCK_MENU_MAX 5U        //菜单最大可选编号


static char enter_password[MATRIXKEY_BUF_MAX];//密码输入缓存

/**
 * @brief 电子锁管理员模式菜单
 */
static void LockApp_ShowMenu(void)
{
    printf("-------- Menu Start --------\r\n");
    printf("0.Change Password.\r\n");
    printf("1.Fingerprint Enter.\r\n");
    printf("2.Fingerprint Match.\r\n");
    printf("3.Fingerprint Delete.\r\n");
    printf("4.Fingerprint Review.\r\n");
    printf("5.Clear all fingerprints.\r\n");
    printf("-------- Menu End --------\r\n");
}

/**
 * @brief 串口接收的数字字符串转化成具体的整型
 * @param string  选项字符串
 * @param int_number 返还的整型数值
 * @param max_num 整型最大值
 * @param min_num 整型最小值
 * @retval HAL_StatusTypeDef
 */
static HAL_StatusTypeDef LockApp_ChoiceNum(const uint8_t *string, uint16_t *int_number,
                                           const uint16_t max_num, const uint16_t min_num)
{
    uint16_t num = 0U;                  //接收转换后的字符串
    uint16_t digit = 0U;                //字符串每位的缓存

    if (string == NULL || int_number == NULL || string[0] == '\0')      //传入变量合法性判断
        return HAL_ERROR;

    for (uint16_t i = 0U; string[i] != '\0'; i++)                       //遍历以 '\0' 结尾的字符串，逐字符处理
    {
        if (i >= CH340_RX_SIZE)                                         //判断字符长度是否超出缓冲区最大值
            return HAL_ERROR;

        if (string[i] < '0' || string[i] > '9')                         // 将 ASCII 数字字符 ('0'~'9') 转换为对应数值 (0~9)
            return HAL_ERROR;

        digit = (uint16_t)(string[i] - '0');                            //字符转换成

        if (num > (uint16_t)((0xFFFFU - digit) / 10U))                  //乘法前进位溢出防护
            return HAL_ERROR;

        num = (uint16_t)(num * 10U + digit);                            //进位加上当前字符数值

        if (num > max_num || num < min_num)                             //是否超出给定的最大、最小值
            return HAL_ERROR;
    }

    *int_number = num;                                                  //通过指针传回整形
    return HAL_OK;
}

/**
 * @brief 开门程序。可自行添加后续的操作和判断
 */

void Door_open()
{
    printf("Door open\r\n");
}
/**
 * @brief 开门失败后的锁死程序。可自行添加后续的操作和判断
 */

void Door_lock()
{
    printf("Door lock\r\n");
}


/**
 * @brief 清除密码当前输入进度
 */
void LockApp_ClearPwdInput()
{
    memset(enter_password, 0, sizeof(enter_password));  //清除密码缓存
    Matrix_Input_Reset();                               //重置矩阵密码输入进度和标志位
}

/**
 * @brief 密码锁应用层调用主函数。
 */
void lock_app(void)
{

    static uint8_t s_show_menu_flag = 0U;       //是否显示菜单标志位
    static ch340_rxsta_t read_status;           //串口字符串接收状态
    static uint16_t choice = 0U;                //菜单选项
    static uint8_t retry = RETRY_TIME;          //指纹、密码开门重试次数

    s_matrix_evt matrix_evt;                    //矩阵键盘本轮事件
    s_fp_evt fp_evt;                            //指纹唤醒比对事件
    uint8_t sl_string[CH340_RX_SIZE] = {0};     //字符串接收缓存

    //是否指纹操作中
    if (Fingerprint_UI_IsBusy() == 1U)
    {
        Fingerprint_UI(CH340_RX_NO_DATA, sl_string);    //轮询推进一次指纹系统的事件进度
        if (Fingerprint_UI_IsBusy() == 0U)                        //判断是否操作中
            s_show_menu_flag = 0U;                                //操作接收，显示菜单
        return;
    }

    //是否修改密码中
    if (Matrix_PWD_Change_IsBusy() == 1U)
    {
        if (Matrix_PWD_Change() != HAL_BUSY)          //轮询推进一次密码修改事件进度，并判断是否完成
            s_show_menu_flag = 0U;                    //操作接收，显示菜单
        return;
    }

    //展示菜单
    if (s_show_menu_flag == 0U)
    {
        Matrix_Get_PWD();               //读取stm32flash获取最新的密码
        s_show_menu_flag = 1U;          //重置显示菜单标志位，下一次不显示
        LockApp_ShowMenu();             //显示菜单
    }

    //按键密码匹配
    matrix_evt = Matrix_GetEvt(enter_password);     //获取当前密码输入事件进度
    if (matrix_evt == MATRIX_EVT_ENTER)             //按下确认键
    {
        //比较密码
        if (retry <= 1U)                            //失败达次数上限
        {
            retry = RETRY_TIME;                 //重置可重试次数
            Door_lock();//门锁进入锁定状态
            LockApp_ClearPwdInput();//清除密码输入进度
        }
        else if (Matrix_PWD_Verify(enter_password, MATRIXKEY_PWD_LEN) == HAL_OK)//密码匹配成功
        {
            Door_open();//执行开门程序
            LockApp_ClearPwdInput();//清除密码输入进度
            s_show_menu_flag = 0U;//重新显示菜单
            retry = RETRY_TIME;//重置可重试次数
        }
        else
        {
            if (retry > 0U)//密码错误，可重试次数减一
                retry--;
            printf("pwd wrong, please enter again. last %u times.\r\n", (unsigned)retry);
        }

    }

    //菜单选择
    read_status = CH340_ReadStr(sl_string, (uint16_t)CH340_RX_SIZE);        //从串口获取输入的选项
    if (read_status == CH340_RX_OK)
    {
        if (LockApp_ChoiceNum(sl_string, &choice, LOCK_MENU_MAX, 0U) == HAL_OK)     //数字字符 ('0'~'9') 转换为对应数值 (0~9)
        {
            if (choice == 0U)       //修改密码
            {
                Matrix_PWD_Change_Start();
                Matrix_PWD_Change();
            }
            else//指纹相关操作的选项
            {
                Fingerprint_UI(CH340_RX_OK, sl_string);//传入接收状态和选项
            }
        }

    }

    //指纹匹配
    fp_evt = Fingerprint_GetWakeup_Evt();       //获取指纹匹配的事件进度
    if (fp_evt == FP_EVT_NOMATCH)       //匹配失败
    {
        if (retry <= 1U)
        {
            retry = RETRY_TIME;     //重置可重试次数
            Door_lock();    //门锁锁定
            LockApp_ClearPwdInput();//清除按键输入进度
            s_show_menu_flag = 0U;//重新显示菜单
        }
        if (retry > 0U)     //可重试次数减一
            retry--;
        printf("fp wrong, please put your finger again. last %u times.\r\n", (unsigned)retry);
    }
    else if (fp_evt == FP_EVT_MATCH)    //匹配成功
    {
        Door_open();//开锁
        LockApp_ClearPwdInput();//清除按键输入进度
        retry = RETRY_TIME; //重置可重试次数
        s_show_menu_flag = 0U;//显示菜单
    }
}
