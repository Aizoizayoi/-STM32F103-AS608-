//
// Created by Administrator on 2026/12/7.
//
#include "stm32f1xx_hal.h"
#include <stdio.h>
#include <string.h>
#include "matrixkey_app.h"
#include "ch340_drv.h"
#include "pcf8574_drv.h"
#include "stm32flash_drv.h"


#define STM32_FLASH_ADD 0x0800FC00U //要写入、读取的stm32 flash首地址

/* 串口改密步骤 */
typedef enum
{
    PWD_CHANGE_IDLE = 0,     /* 空闲，未在改密 */
    PWD_CHANGE_OLDVRF,       /* 校验旧密码 */
    PWD_CHANGE_NEWENTER,     /* 输入新密码第一次 */
    PWD_CHANGE_NEWENTER2,    /* 输入新密码第二次确认 */
} s_pwd_change;

static s_pwd_change s_pwd_step=PWD_CHANGE_IDLE; //密码修改当前进度
static uint8_t s_pwd_retry=PWD_CHANGE_RETRY;    //密码可重试次数
static uint8_t s_pwd_wait_idle = 0U;            //串口等空标志位
static char current_password[MATRIXKEY_BUF_MAX]=MATRIXKEY_DEFAULT_PWD;   //当前密码

/**
 * @brief 4*4矩阵按键映射成常见密码锁3*4按键
 * @param key
 * @return char 对应的按键值
 */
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

/**
 * @brief 密码比对
 * @param pwd 输入的密码
 * @param len 密码规范长度
 * @retval HAL_StatusTypeDef
 */
HAL_StatusTypeDef Matrix_PWD_Verify(char *pwd, const uint16_t len)
{
    if (pwd == NULL || len == 0U || len >= MATRIXKEY_BUF_MAX)
        return HAL_ERROR;
    if (strlen(pwd) != len)
        return HAL_ERROR;
    if (strcmp(pwd,current_password)!=0)
        return HAL_ERROR;
    return HAL_OK;
}

/**
 * @brief 验证串口输入的字符串的每一位是否是数字
 * @param string 串口输入的字符串
 * @param len 长度限制
 * @retval HAL_StatusTypeDef
 */
HAL_StatusTypeDef Matrix_String_Verify(const char *string, const uint16_t len)
{
    //第几位字符

    if (string == NULL  || string[0] == '\0' || len==0U || len >= MATRIXKEY_BUF_MAX)		//判断传入的指针非空或是否字符串内容为空
        return HAL_ERROR;												//返还ERR

    for (uint16_t i = 0; string[i] != '\0'; i++)					//提取每一位字符进行转换
    {
        if (i >= MATRIXKEY_BUF_MAX)
            return HAL_ERROR;
        if (string[i] < '0' || string[i] > '9'			)//非数字字符为非法字符
            return HAL_ERROR;							//返还ERR

    }
    if (strlen(string)!=len)    //密码长度验证
        return HAL_ERROR;
    return HAL_OK;
}


/*  ----------------- 最新密码的读写  -----------------   */

/**
 * @brief 把密码保存到stm32 flash中
 * @retval HAL_StatusTypeDef
 */
HAL_StatusTypeDef Matrix_Save_PWD()
{
    uint32_t pwd_words[MATRIXKEY_PWD_WORDS] = {0};      //写入缓存
    memcpy(pwd_words, current_password, MATRIXKEY_PWD_BYTES);   //密码迁移
    return Stm32flash_WritePage(STM32_FLASH_ADD, pwd_words, MATRIXKEY_PWD_WORDS);   //写入密码
}

/**
 * @brief 把密码从stm32 flash中读出来
 * @retval HAL_StatusTypeDef
 */
HAL_StatusTypeDef Matrix_Get_PWD()
{
    uint32_t pwd_words[MATRIXKEY_PWD_WORDS] = {0};   //接收缓存
    char pwd_buf[MATRIXKEY_BUF_MAX] = {0};           //Flash读出的密码暂存

    Stm32flash_ReadData(STM32_FLASH_ADD, pwd_words, MATRIXKEY_PWD_WORDS);   //读字
    memcpy(pwd_buf, pwd_words, MATRIXKEY_PWD_BYTES); //密码迁移
    pwd_buf[MATRIXKEY_PWD_LEN] = '\0';               //转换成字符串

    if (Matrix_String_Verify(pwd_buf, MATRIXKEY_PWD_LEN) == HAL_OK) //Flash中是合法的6位数字密码
        strcpy(current_password, pwd_buf);
    else
        strcpy(current_password, MATRIXKEY_DEFAULT_PWD); //空白或损坏时回退默认密码

    return HAL_OK;
}

/*----------------- 密码修改 -----------------*/

/**
 * @brief 密码是否修改中
 * @return 1 修改中
 * @return 0 未修改
 */
uint8_t Matrix_PWD_Change_IsBusy(void)
{
    return (s_pwd_step != PWD_CHANGE_IDLE) ? 1U : 0U;
}

/**
 * @brief 启动修改密码流程：重置状态机步骤与重试次数，并提示输入旧密码
 */
void Matrix_PWD_Change_Start(void)
{
    s_pwd_wait_idle=1;      // 置位空闲等待标志，表示当前处于等待用户输入状态
    s_pwd_retry=PWD_CHANGE_RETRY;       // 初始化密码修改允许的最大重试次数
    s_pwd_step=PWD_CHANGE_OLDVRF;       // 将修改密码状态机切换到“验证旧密码”阶段
    printf("\r\n======== Change Password ========\r\n");
    printf("Please input the old password:\r\n");
}

/**
 * @brief 密码修改标志位重置
 */
void Matrix_PWD_Change_Reset(void)
{
    s_pwd_wait_idle=0;
    s_pwd_retry=PWD_CHANGE_RETRY;
    s_pwd_step=PWD_CHANGE_IDLE;
}

/**
 * @brief 密码修改程序
 * @retval HAL_StatusTypeDef
 */
HAL_StatusTypeDef Matrix_PWD_Change(void)
{
    char sl_string[MATRIXKEY_BUF_MAX];  //接收缓存
    char old_pwd[MATRIXKEY_BUF_MAX];    //旧密码
    static char pwd_buf[MATRIXKEY_BUF_MAX]; //新密码
    static char pwd_buf2[MATRIXKEY_BUF_MAX]; //新密码的第二次输入
    ch340_rxsta_t read_status;  //接收状态

    read_status = CH340_ReadStr((uint8_t *)sl_string, (uint16_t)MATRIXKEY_BUF_MAX); //串口输入密码

    //无用处，防御性检测
    if (s_pwd_step==PWD_CHANGE_IDLE)
        return HAL_OK;

    //清除残留帧，选项进来后等一次串口空闲。此时用户还没来得及按下按键，留有的数据是残留帧而非用户输入的
    if (s_pwd_wait_idle!=0)
    {
        if (read_status==CH340_RX_NO_DATA)
            s_pwd_wait_idle=0;
        return HAL_BUSY;
    }

    //等待输入
    if(read_status==CH340_RX_NO_DATA)
        return HAL_BUSY;

    //接收异常，重新接收
    if (read_status!=CH340_RX_OK)
    {
        Matrix_PWD_Change_Reset();
        return HAL_ERROR;
    }

    //接收成功
    printf("Received.\r\n");

    switch (s_pwd_step)
    {
        //验证旧密码
    case PWD_CHANGE_OLDVRF:
        if (strlen(sl_string) >= MATRIXKEY_BUF_MAX)     //验证输入的密码的长度
        {
            Matrix_PWD_Change_Reset();
            return HAL_ERROR;
        }

        strcpy(old_pwd,sl_string);  //接收转存
        if (strcmp(old_pwd,current_password)!=0)    //比对输入的旧密码和当前密码是否匹配
        {
            if (!s_pwd_retry)   //无可重试次数
            {
                printf("Wrong too many times, back to menu.\r\n");
                Matrix_PWD_Change_Reset();
                return HAL_ERROR;
            }
            s_pwd_retry--;  //可重试次数减一
            printf("Wrong old password, please try again, last %d times\r\n", s_pwd_retry);
            printf("Please input the old password:\r\n");
            return HAL_BUSY;
        }

        //匹配成功
        s_pwd_retry=PWD_CHANGE_RETRY;   //重置可重试数
        s_pwd_step=PWD_CHANGE_NEWENTER; //状态机切换至“输入新密码”
        printf("Please enter a new password\r\n");
        return HAL_BUSY;
    //输入新密码
    case PWD_CHANGE_NEWENTER:
        if (strlen(sl_string) >= MATRIXKEY_BUF_MAX) //长度判断
        {
            Matrix_PWD_Change_Reset();
            return HAL_ERROR;
        }
        
        strcpy(pwd_buf,sl_string);  //接收转存
        if (Matrix_String_Verify(pwd_buf,MATRIXKEY_PWD_LEN)!=HAL_OK)    //字符串合法性验证
        {
            if (!s_pwd_retry)
            {
                printf("Wrong too many times, back to menu.\r\n");
                Matrix_PWD_Change_Reset();
                return HAL_ERROR;
            }
            //字符串非法
            s_pwd_retry--;
            printf("Input illegal, please try again, last %d times\r\n", s_pwd_retry);
            printf("Please input the new password again:\r\n");
            return HAL_BUSY;
        }
        //字符串合法
        memset(sl_string, 0, sizeof(sl_string));    //清空接收缓存
        printf("Please re-enter the new password\r\n"); 
        s_pwd_retry=PWD_CHANGE_RETRY;   
        s_pwd_step=PWD_CHANGE_NEWENTER2;    //状态机切换至“再次输入新密码”
        return HAL_BUSY;
        
        //再次输入新密码
    case PWD_CHANGE_NEWENTER2:  
        if (strlen(sl_string) >= MATRIXKEY_BUF_MAX) //长度判断
        {
            Matrix_PWD_Change_Reset();
            return HAL_ERROR;
        }   
        strcpy(pwd_buf2,sl_string); //接收转存
        if (Matrix_String_Verify(pwd_buf2,MATRIXKEY_PWD_LEN)!=HAL_OK || strcmp(pwd_buf,pwd_buf2)!=0)    //比对两次新密码
        {
            if (!s_pwd_retry)   //无可重试次数
            {
                printf("Wrong too many times, back to menu.\r\n");
                Matrix_PWD_Change_Reset();
                return HAL_ERROR;
            }

            //两次密码不匹配
            s_pwd_retry--;
            printf("New passwords do not match, please try again, last %d times\r\n", s_pwd_retry);
            memset(sl_string, 0, sizeof(sl_string));    //清空接收缓存
            s_pwd_step=PWD_CHANGE_NEWENTER; //状态机切回第一次输入新密码
            printf("Please input the new password:\r\n");
            return HAL_BUSY;
        }
        //两次密码比对成功
        printf("Password change Password changed successfully\r\n");
        strcpy(current_password,pwd_buf2);//将新密码更新为现密码
        current_password[MATRIXKEY_PWD_LEN] = '\0'; //补充字符串尾
        Matrix_Save_PWD();  //将新密码存到stm32 flash中
        Matrix_PWD_Change_Reset();  //重置改密各个标志位
        return HAL_OK;
        break;
    default:
        Matrix_PWD_Change_Reset(); //重置改密各个标志位
        return HAL_ERROR;
    }
}



/* ----------------- 密码锁按键输入密码匹配部分 ----------------- */

static uint8_t s_pwd_input_len=0;   //当前输入长度
static uint8_t s_full_tips_shown=0; // 1：输入已达最大长度

/**
 * @brief //输入进度重置
 */
void Matrix_Input_Reset()
{
    s_pwd_input_len = 0;
    s_full_tips_shown = 0U;
}

/**
 * @brief 获取当前输入状态
 * @param password
 * @retval s_matrix_evt
 */
s_matrix_evt Matrix_GetEvt(char *password)
{
    s_Key3x4_t key; //输入的键位
    char ch;        //数字键对应的字符 '0'~'9'

    if (password == NULL)   //传入值非空检测
        return MATRIX_EVT_IDLE;

    if (s_pwd_input_len >= MATRIXKEY_BUF_MAX)   //输入长度回退到规范值，防止越界
        s_pwd_input_len = (uint8_t)(MATRIXKEY_BUF_MAX - 1U);

    key = PCF8574_Keypad3x4_Receive();  //获取按键值

    //无按键按下
    if (key==KEY34_NONE)
        return MATRIX_EVT_IDLE;

    //接收到并映射按键
    ch=Matrix_KeyToChar(key);

    //按键为回车
    if (key==KEY34_ENTER)
    {
        password[s_pwd_input_len]='\0';
        s_pwd_input_len=0;
        s_full_tips_shown=0;
        printf("Password Enter: %s\r\n", password);
        return MATRIX_EVT_ENTER;
    }

    //按键为退位键
    if (key==KEY34_BACKSPACE)
    {
        if (s_pwd_input_len>0)
            s_pwd_input_len--;
        s_full_tips_shown=0;
        password[s_pwd_input_len]='\0';
        printf("Password: %s\r\n", password);
        return MATRIX_EVT_BACKSPACE;
    }

    //按键非法
    if (ch == '\0')
        return MATRIX_EVT_IDLE;


    if (s_pwd_input_len>=MATRIXKEY_PWD_LEN)  //密码是否达最大长度
    {
        if (s_full_tips_shown==0)
        {
            s_full_tips_shown=1;
            printf("Password full (%u digits), press Enter.\r\n",(unsigned)MATRIXKEY_PWD_LEN); //提示达到最大长度，需要回车确认
        }
        return MATRIX_EVT_DIGIT;    //事件返还：数字键
    }

    //密码未达到最大长度
    password[s_pwd_input_len++] = ch;   //将新键值添加到缓冲区
    password[s_pwd_input_len] = '\0';   //串位补'\0'
    printf("Password: %s\r\n", password);   //打印当前缓冲区值
    return MATRIX_EVT_DIGIT;    //事件返还：数字键

}

