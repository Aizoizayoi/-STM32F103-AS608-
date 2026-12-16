/**
  ******************************************************************************
  * @file    fingerprint_app.h
  * @brief   AS608 指纹应用接口：菜单、录入、比对，以及本机姓名映射表。
  * @note    finger_result_t 是本机结果，与模块确认码 as608_ack_t 无关。
  *          模块库页从 0 起算，0 是合法页；对外显示的页号为本机下标 + 1。
  ******************************************************************************
  */

#ifndef CUBEMX_TEMP_FINGERPRINT_APP_H
#define CUBEMX_TEMP_FINGERPRINT_APP_H

#include <stdint.h>
#include "fingerprint/as608_drv.h"

#define FINGER_NAME_MAX_LEN     10U     /* 名称最大长度，含结尾 '\0' */
#define FINGER_MAP_LIMIT        16U     /* 映射表容量。下标 0～15，即记事本页号 */

/*----------- 超时时间设定 ----------*/
#define MENU_WAIT_CHOICE		20000U
#define DELETE_TIMEOUT			20000U
#define ENROLL_TIMEOUT			20000U
#define ENROLL_SAMEFINGER_TIMEOUT			10000U
#define MATCH_TIMEOUT			20000U
#define WAKEUP_FINGERPRESS_TIMEOUT			300U		//按压消抖
#define WAKEUP_FINGERLOOSEN_TIMEOUT			100U		//抬手消抖
typedef struct
{
    uint16_t page_id;                       /* 对外页号。录入后为下标 + 1（1～16），空位为 0 */
    uint8_t  used;                          /* 0：空位；1：已录入 */
    uint8_t  name[FINGER_NAME_MAX_LEN];     /* 指纹名称 */
} finger_map_t;

/* 本机函数结果，不是 AS608 确认码 */
typedef enum
{
    FINGER_OK = 0,          /* 成功 */
    FINGER_TIMEOUT,         /* 等待超时 */
    FINGER_ERR,             /* 参数、指针或内容非法 */
    FINGER_RETRY,           /* 需要重试 */
    FINGER_BUSY,            /* 正忙 */
    FINGER_OVERFLOW         /* 数值或长度超出上限 */
} finger_result_t;

/* 录入过程的内部步骤 */
typedef enum
{
    FINGER_STEP_START = 0,  /* 保留。当前流程从采图开始 */
    FINGER_STEP_IMG,        /* 采集图像 */
    FINGER_STEP_CHAR,       /* 生成特征 */
    FINGER_STEP_MATCH,      /* 比对两次特征 */
    FINGER_STEP_MERGE,      /* 合并成模板 */
    FINGER_STEP_STORE       /* 写入指纹库 */
} finger_step_t;

/* 菜单状态。串口输入 N 后进入 FINGER_MENU_START 之后的第 N 项 */
typedef enum
{
	FINGER_MENU_HOME = 0x00,    /* 等待选择 */
	FINGER_MENU_ENROLL = 0x01,  /* 录入 */
	FINGER_MENU_MATCH = 0x02,   /* 比对 */
	FINGER_MENU_DELETE = 0x03,  /* 按页号删除 */
	FINGER_MENU_LIST = 0x04,    /* 查看已录入项 */
	FINGER_MENU_CLEAR = 0x05,   /* 清空指纹库 */
	FINGER_MENU_UPDATE = 0x06,  /* 把映射表写入记事本 */
	FINGER_MENU_END = 0x07,     /* 退出 */
	FINGER_MENU_WAKEUP = 0x08,  /* 触摸唤醒后的比对 */
	FINGER_MENU_COUNT           /* 状态个数 */
} finger_menu_t;

typedef enum
{
	FP_EVT_IDLE=0,
	FP_EVT_MATCH,
	FP_EVT_NOMATCH,
	FP_EVT_ERR
}s_fp_evt;


void Fingerprint_UI(ch340_rxsta_t read_status,uint8_t *sl_string);                           /* 周期调用的菜单与唤醒消抖 */
void Fingerprint_LockUI(finger_menu_t s_menu);

void Fingerprint_OpenDoor(void);
void Fingerprint_ReadIndexTable(void);                 /* 读取并打印模板索引表 */
void Fingerprint_Menu_Match(void);                     /* 采集一枚指纹并搜索指纹库 */
void Fingerprint_Menu_Clear(void);                     /* 清空模块指纹库 */
HAL_StatusTypeDef FingerPrint_Menu_Wakeup(void);        /* 唤醒后比对，完成后回到起始状态 */
finger_menu_t Fingerprint_Menu_ShowFPList(void);       /* 打印已录入的映射表项 */
finger_menu_t Fingerprint_Menu_Delete(void);           /* 按对外页号删除一枚指纹 */

as608_ack_t Fingerprint_Enroll(uint16_t page_id);      /* 两次按压，把模板写入指定库页 */
as608_ack_t Fingerprint_Delete(uint16_t page_id, uint16_t count);
void Fingerprint_Get_ValidTempletenum(uint16_t *valid_n); /* 读取有效模板个数 */
as608_ack_t AS608_StoreFPMap(const finger_map_t *FPmap);  /* 把整张映射表写入记事本 */
void AS608_GetFPMap(finger_map_t *FPmap);                 /* 从记事本读回整张映射表 */
uint8_t Fingerprint_UI_IsBusy(void);
void Fingerprint_UI_ToHome(void);

s_fp_evt Fingerprint_GetWakeup_Evt(void);

#endif //CUBEMX_TEMP_FINGERPRINT_APP_H
