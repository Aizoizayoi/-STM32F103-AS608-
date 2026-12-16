
//
// Created by Administrator on 2026/12/11.
//
#include "matrixkey_app.h"
#include "lock_app.h"
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#include "ch340_drv.h"
#include "fingerprint_app.h"
#include "matrixkey_app.h"
#include "ch340_drv.h"
#include "pcf8574_drv.h"
#include "stm32f1xx_hal.h"
#define RETRY_TIME 5
#define LOCK_MENU_END 6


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
  * @brief  将串口收到的数字字符串转为整数，并做范围检查
  * @param  string      输入字符串（纯数字）
  * @param  int_number  输出整型结果
  * @param  max_num     允许的最大值
  * @param  min_num     允许的最小值
  * @retval HAL_OK 合法；HAL_ERROR 非法或越界
  */
static HAL_StatusTypeDef LockApp_ChoiceNum(const uint8_t *string, uint16_t *int_number,
                                           const uint16_t max_num, uint16_t min_num)
{
    uint16_t num = 0;

    if (string == NULL || int_number == NULL || string[0] == '\0')
        return HAL_ERROR;

    for (uint16_t i = 0; string[i] != '\0'; i++)
    {
        if (string[i] < '0' || string[i] > '9')
            return HAL_ERROR;

        num = (uint16_t)(num * 10u + (uint16_t)(string[i] - '0'));
        if (num > max_num)
            return HAL_ERROR;
    }

    if (num < min_num)
        return HAL_ERROR;

    *int_number = num;
    return HAL_OK;
}

void Door_open()
{
    printf("Door open\r\n");
}
void Door_lock()
{
    printf("Door lock\r\n");
}

#define LOCK_MENU_MAX 5
static char enter_password[MATRIXKEY_BUF_MAX];

void LockApp_ClearPwdInput()
{
    memset(enter_password,0,sizeof(enter_password));
    Matrix_Input_Reset();
}


void lock_app(void)
{

    static uint8_t s_show_menu_flag=0;
    static ch340_rxsta_t read_status;
    static uint16_t choice;
    static uint8_t retry=RETRY_TIME;
    s_matrix_evt matrix_evt;             /* 矩阵键盘本轮事件 */
    s_fp_evt fp_evt;                     /* 指纹唤醒比对事件 */
    uint8_t sl_string[CH340_RX_SIZE];

    //是否指纹操作中
    if (Fingerprint_UI_IsBusy()==1)
    {
        Fingerprint_UI(CH340_RX_NO_DATA,sl_string);
        if (Fingerprint_UI_IsBusy()==0)
            s_show_menu_flag=0;
        return;
    }

    //是否修改密码中
    if (Matrix_PWD_Change_IsBusy()==1)
    {
        if (Matrix_PWD_Change()!=HAL_BUSY)
            s_show_menu_flag=0;
        return;
    }

    //展示菜单
    if (s_show_menu_flag==0)
    {
        Matrix_Get_PWD();
        s_show_menu_flag=1;
        LockApp_ShowMenu();
    }

    //按键密码匹配
    matrix_evt = Matrix_GetEvt(enter_password);
    if (matrix_evt==MATRIX_EVT_ENTER)
    {
        //比较密码
        if (retry<=1)
        {
            retry=RETRY_TIME;
            Door_lock();
            LockApp_ClearPwdInput();
        }
        else if (Matrix_PWD_Verify(enter_password,MATRIXKEY_PWD_LEN)==HAL_OK)
        {
            Door_open();
            LockApp_ClearPwdInput();
            s_show_menu_flag=1;
        }
        else
        {
            retry--;
            printf("pwd wrong, please enter again. last %d times.\r\n",retry);
        }

    }



    
    //菜单选择
    read_status = CH340_ReadStr(sl_string, CH340_RX_SIZE);
    if (read_status==CH340_RX_OK)
    {
        printf("Choice is %s\r\n",(char *)sl_string);
        if (LockApp_ChoiceNum(sl_string,&choice,LOCK_MENU_MAX,0)==HAL_OK)
        {
            if (choice==0)
            {
                Matrix_PWD_Change_Start();
                Matrix_PWD_Change();
            }
             else
            {
                Fingerprint_UI(CH340_RX_OK, sl_string);
            }
        }

    }

    //指纹匹配
    fp_evt = Fingerprint_GetWakeup_Evt();
    if (fp_evt==FP_EVT_NOMATCH)
    {
        if (retry<=1)
        {
            retry=RETRY_TIME;
            Door_lock();
            LockApp_ClearPwdInput();
        }
        retry--;
        printf("fp wrong, please put your finger again. last %d times.\r\n",retry);
    }
    else if (fp_evt==FP_EVT_MATCH)
    {
        Door_open();
        LockApp_ClearPwdInput();
        s_show_menu_flag=1;
    }
}