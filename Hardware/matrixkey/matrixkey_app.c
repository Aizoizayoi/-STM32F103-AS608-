//
// Created by Administrator on 2026/12/7.
//
#include "stm32f1xx_hal.h"
#include "matrixkey_app.h"
#include <stdio.h>
#include <string.h>

#include "ch340_drv.h"
#include "pcf8574_drv.h"
#include "stm32flash_drv.h"



/* 串口改密步骤 */
typedef enum
{
    PWD_CHANGE_IDLE = 0,     /* 空闲，未在改密 */
    PWD_CHANGE_OLDVRF,       /* 校验旧密码 */
    PWD_CHANGE_NEWENTER,     /* 输入新密码第一次 */
    PWD_CHANGE_NEWENTER2,    /* 输入新密码第二次确认 */
} s_pwd_change;



static s_pwd_change s_pwd_step=PWD_CHANGE_IDLE;
static uint8_t s_pwd_retry=PWD_CHANGE_RETRY;
static uint8_t s_pwd_wait_idle = 0U;
static char current_password[MATRIXKEY_BUF_MAX]="123456";
 #define STM32_FLASH_ADD 0x0800FC00U

HAL_StatusTypeDef Matrix_Save_PWD()
{
    return Stm32flash_WritePage(STM32_FLASH_ADD,(uint32_t *)current_password,MATRIXKEY_PWD_LEN+1);
}

HAL_StatusTypeDef Matrix_Get_PWD()
{
    Stm32flash_ReadData(STM32_FLASH_ADD,(uint32_t *)current_password,MATRIXKEY_PWD_LEN+1);
    printf("Current password:%s\r\n",current_password);
    return HAL_OK;
}

HAL_StatusTypeDef Matrix_PWD_Verify(char *pwd, const uint16_t len)
{
    if (strcmp(pwd,current_password)!=0)
        return HAL_ERROR;
    return HAL_OK;
}


HAL_StatusTypeDef Matrix_String_Verify(const char *string, const uint16_t len)
{
    //第几位字符

    if (string == NULL  || string[0] == '\0' || len==0)		//判断传入的指针非空或是否字符串内容为空
        return HAL_ERROR;												//返还ERR

    for (uint16_t i = 0; string[i] != '\0'; i++)					//提取每一位字符进行转换
    {
        if (string[i] < '0' || string[i] > '9'			)//非数字字符为非法字符
            return HAL_ERROR;							//返还ERR

    }
    if (strlen(string)!=len)
        return HAL_ERROR;
    return HAL_OK;
}

uint8_t Matrix_PWD_Change_IsBusy(void)
{
    return (s_pwd_step != PWD_CHANGE_IDLE) ? 1U : 0U;
}


void Matrix_PWD_Change_Start()
{
    s_pwd_wait_idle=1;
    s_pwd_retry=PWD_CHANGE_RETRY;
    s_pwd_step=PWD_CHANGE_OLDVRF;
    printf("\r\n======== Change Password ========\r\n");
    printf("Please input the old password:\r\n");
}


void Matrix_PWD_Change_Reset()
{
    s_pwd_wait_idle=0;
    s_pwd_retry=PWD_CHANGE_RETRY;
    s_pwd_step=PWD_CHANGE_IDLE;
}

HAL_StatusTypeDef Matrix_PWD_Change(void)
{
    char sl_string[MATRIXKEY_BUF_MAX];
    char old_pwd[MATRIXKEY_BUF_MAX];
    static char pwd_buf[MATRIXKEY_BUF_MAX];
    static char pwd_buf2[MATRIXKEY_BUF_MAX];
    ch340_rxsta_t read_status;

    read_status = CH340_ReadStr((uint8_t *)sl_string, CH340_RX_SIZE);
    //无用处，防御性检测
    if (s_pwd_step==PWD_CHANGE_IDLE)
        return HAL_OK;

    //清除残留帧
    if (s_pwd_wait_idle!=0)
    {
        if (read_status==CH340_RX_NO_DATA)
            s_pwd_wait_idle=0;
        return HAL_BUSY;
    }


    if(read_status==CH340_RX_NO_DATA)  //等待输入
        return HAL_BUSY;

    if (read_status!=CH340_RX_OK)  //接收异常，重新接收
    {
        Matrix_PWD_Change_Reset();
        return HAL_ERROR;
    }

    printf("Received.\r\n");
    switch (s_pwd_step)
    {
    case PWD_CHANGE_OLDVRF:
        strcpy(old_pwd,sl_string);
        if (strcmp(old_pwd,current_password)!=0)
        {
            if (!s_pwd_retry)
            {
                printf("Wrong too many times, back to menu.\r\n");
                Matrix_PWD_Change_Reset();
                return HAL_ERROR;
            }
            s_pwd_retry--;
            printf("Wrong old password, please try again, last %d times\r\n", s_pwd_retry);
            printf("Please input the old password:\r\n");
            return HAL_BUSY;
        }
        s_pwd_retry=PWD_CHANGE_RETRY;
        s_pwd_step=PWD_CHANGE_NEWENTER;
        printf("Please enter a new password\r\n");
        return HAL_BUSY;
    case PWD_CHANGE_NEWENTER:
        strcpy(pwd_buf,sl_string);
        if (Matrix_String_Verify(pwd_buf,MATRIXKEY_PWD_LEN)!=HAL_OK)
        {
            if (!s_pwd_retry)
            {
                printf("Wrong too many times, back to menu.\r\n");
                Matrix_PWD_Change_Reset();
                return HAL_ERROR;
            }
            s_pwd_retry--;
            printf("Wrong new password, please try again, last %d times\r\n", s_pwd_retry);
            printf("Please input the new password again:\r\n");
            return HAL_BUSY;
        }
        memset(sl_string, 0, sizeof(sl_string));
        printf("Please re-enter the new password\r\n");
        s_pwd_retry=PWD_CHANGE_RETRY;
        s_pwd_step=PWD_CHANGE_NEWENTER2;
        return HAL_BUSY;
    case PWD_CHANGE_NEWENTER2:
        strcpy(pwd_buf2,sl_string);
        if (Matrix_String_Verify(pwd_buf2,MATRIXKEY_PWD_LEN)!=HAL_OK || strcmp(pwd_buf,pwd_buf2)!=0)
        {
            if (!s_pwd_retry)
            {
                printf("Wrong too many times, back to menu.\r\n");
                Matrix_PWD_Change_Reset();
                return HAL_ERROR;
            }
            s_pwd_retry--;
            printf("New passwords do not match, please try again, last %d times\r\n", s_pwd_retry);
            memset(sl_string, 0, sizeof(sl_string));
            s_pwd_step=PWD_CHANGE_NEWENTER;
            printf("Please input the new password:\r\n");
            return HAL_BUSY;
        }

        printf("Password change Password changed successfully\r\n");
        strcpy(current_password,pwd_buf2);
        Matrix_Save_PWD();
        Matrix_PWD_Change_Reset();
        return HAL_OK;
        break;
    default:
        Matrix_PWD_Change_Reset();
        return HAL_ERROR;
    }
}


HAL_StatusTypeDef matrix_pwd_verify(char *password,uint8_t len)
{
    if (password==NULL || len==0)
        return HAL_ERROR;

    if (strlen(password)!=len)
        return HAL_ERROR;

    if (strcmp(password,current_password)==0)
        return HAL_OK;

    memset(password,0,strlen(password));
    return HAL_ERROR;
}

char Matrix_KeyToChar(s_Key3x4_t key)
{
    switch (key)
    {
    case KEY34_0: return '0';
    case KEY34_1: return '1';
    case KEY34_2: return '2';
    case KEY34_3: return '3';
    case KEY34_4: return '4';
    case KEY34_5: return '5';
    case KEY34_6: return '6';
    case KEY34_7: return '7';
    case KEY34_8: return '8';
    case KEY34_9: return '9';
    default:      return '\0';
    }
}
static uint8_t s_pwd_input_len=0;
static uint8_t s_full_tips_shown=0;

void Matrix_Input_Reset()
{
    s_pwd_input_len = 0;
    s_full_tips_shown = 0U;
}


s_matrix_evt Matrix_GetEvt(char *password)
{


    s_Key3x4_t key;
    char ch;        /* 数字键对应的字符 '0'~'9' */

    if (password == NULL)
        return MATRIX_EVT_IDLE;

    key = PCF8574_Keypad3x4_Receive();
    if (key==KEY34_NONE)
        return MATRIX_EVT_IDLE;

    ch=Matrix_KeyToChar(key);

    if (key==KEY34_ENTER)
    {
        password[s_pwd_input_len]='\0';
        s_pwd_input_len=0;
        s_full_tips_shown=0;
        printf("Password Enter: %s\r\n", password);
        return MATRIX_EVT_ENTER;
    }


    if (key==KEY34_BACKSPACE)
    {
        if (s_pwd_input_len>0)
            s_pwd_input_len--;
        s_full_tips_shown=0;
        password[s_pwd_input_len]='\0';
        printf("Password: %s\r\n", password);
        return MATRIX_EVT_BACKSPACE;
    }

    if (s_pwd_input_len>=MATRIXKEY_PWD_LEN)
    {
        if (s_full_tips_shown==0)
        {
            s_full_tips_shown=1;
            printf("Password full (%u digits), press Enter.\r\n",
                   (unsigned)MATRIXKEY_PWD_LEN);
        }
        return MATRIX_EVT_DIGIT;
    }


    password[s_pwd_input_len++] = ch;
    password[s_pwd_input_len] = '\0';
    printf("Password: %s\r\n", password);
    return MATRIX_EVT_DIGIT;

}

