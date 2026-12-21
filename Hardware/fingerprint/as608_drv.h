//
// Created by Administrator on 2026/12/1.
//

#ifndef CUBEMX_TEMP_AS608_DRV_H
#define CUBEMX_TEMP_AS608_DRV_H


#include <stdint.h>


#define AS608_CHAR_BUF1     0x01U   /* 特征文件缓冲区1 CharBuffer1 */
#define AS608_CHAR_BUF2     0x02U   /* 特征文件缓冲区2 CharBuffer2 */
#define AS608_PAGE_MAX      1023U   /* 指纹库页号 0..1023，最大1024页 */

extern uint32_t AS608_Address;		//as608地址

typedef enum
{
	AS608_IT_WAKEUP  = 0x00,
	AS608_IT_SLEEP = 0x01,
}AS608_IT_T;


/* 模块确认码 */
typedef enum
{
	AS608_ACK_OK              = 0x00,
	AS608_ACK_PKT_ERR         = 0x01,   /* 收包错误 */
	AS608_ACK_NO_FINGER       = 0x02,   /* 传感器上没有手指 */
	AS608_ACK_IMG_FAIL        = 0x03,   /* 录入图像失败 */
	AS608_ACK_IMG_DRY         = 0x04,   /* 图像太干、太淡 */
	AS608_ACK_IMG_WET         = 0x05,   /* 图像太湿、太糊 */
	AS608_ACK_IMG_MESSY       = 0x06,   /* 图像太乱 */
	AS608_ACK_FEW_FEATURE     = 0x07,   /* 特征点太少 */
	AS608_ACK_NOT_MATCH       = 0x08,   /* 指纹不匹配 */
	AS608_ACK_NOT_FOUND       = 0x09,   /* 库中没有该指纹 */
	AS608_ACK_MERGE_FAIL      = 0x0A,   /* 特征合并失败 */
	AS608_ACK_PAGE_RANGE      = 0x0B,   /* 页号超出指纹库 */
	AS608_ACK_READ_TPL_FAIL   = 0x0C,   /* 读模板失败 */
	AS608_ACK_UP_CHAR_FAIL    = 0x0D,   /* 上传特征失败 */
	AS608_ACK_NO_NEXT_PKT     = 0x0E,   /* 不能接收后续包 */
	AS608_ACK_UP_IMG_FAIL     = 0x0F,   /* 上传图像失败 */
	AS608_ACK_DEL_FAIL        = 0x10,   /* 删除模板失败 */
	AS608_ACK_CLEAR_FAIL      = 0x11,   /* 清空指纹库失败 */
	AS608_ACK_LOW_PWR_FAIL    = 0x12,   /* 不能进入低功耗 */
	AS608_ACK_BAD_PWD         = 0x13,   /* 口令不正确 */
	AS608_ACK_RESET_FAIL      = 0x14,   /* 系统复位失败 */
	AS608_ACK_NO_IMG          = 0x15,   /* 缓冲区没有有效图像 */
	AS608_ACK_UPGRADE_FAIL    = 0x16,   /* 在线升级失败 */
	AS608_ACK_FINGER_STILL    = 0x17,   /* 手指没有移动 */
	AS608_ACK_FLASH_ERR       = 0x18,   /* 读写 FLASH 出错 */
	AS608_ACK_UNDEF           = 0x19,   /* 未定义错误 */
	AS608_ACK_BAD_REG         = 0x1A,   /* 无效寄存器号 */
	AS608_ACK_BAD_REG_VAL     = 0x1B,   /* 寄存器内容错误 */
	AS608_ACK_NOTE_PAGE       = 0x1C,   /* 记事本页码错误 */
	AS608_ACK_PORT_FAIL       = 0x1D,   /* 端口操作失败 */
	AS608_ACK_ENROLL_FAIL     = 0x1E,   /* 自动注册失败 */
	AS608_ACK_DB_FULL         = 0x1F,   /* 指纹库满 */
	AS608_ACK_NEXT_DATA       = 0xF0,   /* 后续数据包，接收正确 */
	AS608_ACK_NEXT_CMD        = 0xF1,   /* 后续数据包，命令包应答 */
	AS608_ACK_BURN_SUM        = 0xF2,   /* 烧写 FLASH 校验和错误 */
	AS608_ACK_BURN_PID        = 0xF3,   /* 烧写 FLASH 包标识错误 */
	AS608_ACK_BURN_LEN        = 0xF4,   /* 烧写 FLASH 包长度错误 */
	AS608_ACK_BURN_TOO_LONG   = 0xF5,   /* 烧写 FLASH 代码过长 */
	AS608_ACK_BURN_FAIL       = 0xF6,   /* 烧写 FLASH 失败 */
	AS608_ACK_COMM_ERR        = 0xFF    /* 本机未收到合法应答 */
} as608_ack_t;

/*通用usart发送数据函数*/
void AS608_SendData(uint8_t data);			//发送一个字节
void AS608_SendBytes(uint8_t *data, uint8_t len);	//发送多个字节，数据指针和长度

/*指令包组包函数*/
void AS608_SendHead(void);				//发送包头
void AS608_SendAddr(void);				//发送地址
void AS608_SendPid(uint8_t pid);			//发送包标识
void AS608_SendLen(uint16_t len);			//发送包长度
void AS608_SendCmd(uint8_t cmd);			//发送命令
void AS608_SendSum(uint16_t sum);			//发送校验和
uint8_t *AS608_WaitFrame(uint16_t timeout_ms);	//等待应答，超时返回NULL

/*as608特定指令发送函数*/
as608_ack_t AS608_GetImage(void);
as608_ack_t AS608_GenChar(uint8_t buf_id);
as608_ack_t AS608_Match(uint16_t *score);
as608_ack_t AS608_Search(uint8_t buf_id, uint16_t start_page, uint16_t page_cnt,
                         uint16_t *page_id, uint16_t *score);
as608_ack_t AS608_RegModel(void);
as608_ack_t AS608_StoreChar(uint8_t buf_id, uint16_t page_id);
as608_ack_t AS608_LoadChar(uint8_t buf_id, uint16_t page_id);
as608_ack_t AS608_UpChar(uint8_t buf_id);
as608_ack_t AS608_DownChar(uint8_t buf_id);
as608_ack_t AS608_UpImage(void);
as608_ack_t AS608_DownImage(void);
as608_ack_t AS608_DeleteChar(uint16_t page_id, uint16_t count);
as608_ack_t AS608_EmptyDb(void);
as608_ack_t AS608_WriteReg(uint8_t reg, uint8_t value);
as608_ack_t AS608_ReadSysPara(uint8_t *para);
as608_ack_t AS608_Enroll(uint16_t *page_id);
as608_ack_t AS608_Identify(uint16_t *page_id, uint16_t *score);
as608_ack_t AS608_SetPwd(uint32_t password);
as608_ack_t AS608_VerifyPwd(uint32_t password);
as608_ack_t AS608_GetRandom(uint8_t *random);
as608_ack_t AS608_SetChipAddr(uint32_t new_addr);
as608_ack_t AS608_ReadInfoPage(void);
as608_ack_t AS608_PortCtrl(uint8_t ctrl);
as608_ack_t AS608_WriteNote(uint8_t page, uint8_t *content);
as608_ack_t AS608_ReadNote(uint8_t page, uint8_t *content);
as608_ack_t AS608_BurnCode(uint8_t mode);
as608_ack_t AS608_FastSearch(uint8_t buf_id, uint16_t start_page, uint16_t page_cnt,
                             uint16_t *page_id, uint16_t *score);
as608_ack_t AS608_GenBinImage(uint8_t img_type);
as608_ack_t AS608_ValidTempletenum(uint16_t *count);
as608_ack_t AS608_ReadIndexTable(uint8_t Page,uint8_t *IndexTable);
as608_ack_t AS608_WakeUp(void);

const char *AS608_AckStr(as608_ack_t ack);		//将确认码转换为可读字符串
extern AS608_IT_T AS608_Wakeup_Status;

uint8_t Get_finger_arm(void);
void Set_finger_arm(uint8_t arm);

#endif //CUBEMX_TEMP_AS608_DRV_H
