/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    fingerprint_app.c
  * @brief   as608指纹识别应用程序，包括指纹录入、指纹匹配、指纹删除、指纹清空等。
  ******************************************************************************
  * @note
  * @details
  *
  ******************************************************************************
*/

#include "main.h"

#include "as608_drv.h"
#include "ch340_drv.h"
#include "fingerprint_app.h"

#include <stdio.h>
#include <string.h>

#include "matrixkey_app.h"

static finger_menu_t s_menu = FINGER_MENU_START;		//状态机状态
static uint32_t s_press_tick;							//唤醒指纹匹配模式下，用于消抖的按压时间
static uint8_t s_press_start_flag;						//唤醒指纹匹配模式下，用于消抖的开始按压标识符
static finger_map_t s_finger_map[FINGER_MAP_LIMIT];		//储存指纹id、名称及使用状态信息的指纹映射表项

/**
  * @brief  把模块确认码以字符串的形式打到调试串口
  * @param  ack as608返还的确认码
  * @retval None
  */
static void Fingerprint_PrintAck(as608_ack_t ack)
{
	printf("%s\r\n", AS608_AckStr(ack));
}

/**
  * @brief  显示选项菜单
  * @return None
  */
static void Fingerprint_Menu_ShowMenu(void)
{
	printf("-------- Menu Start --------\r\n");
	printf("1.Fingerprint Enter.\r\n");
	printf("2.Fingerprint Match.\r\n");
	printf("3.Fingerprint Delete.\r\n");
	printf("4.Fingerprint Review.\r\n");
	printf("5.Clear all fingerprints.\r\n");
	printf("-------- Menu End --------\r\n");
}

/**
  * @brief  数字数组字符串转换为数字
  * @param  string 串口接收的字符串
  * @param  int_number 转换后的整形数字
  * @param  max_num 转后的数字最大允许值
  * @param  min_num 转后的数字最小允许值(这里因为最小值传的是0，uint8不可能小于0，就没有加对最小值的判定)
  * @retval finger_result_t
  */

static finger_result_t Fingerprint_ChoiceNum(const uint8_t *string, uint16_t *int_number,
                                             const uint16_t max_num, uint16_t min_num)
{
	//第几位字符
	uint16_t num = 0;			//转换后的整形

	if (string == NULL || int_number == NULL || string[0] == '\0')		//判断传入的指针非空或是否字符串内容为空
		return FINGER_ERR;												//返还ERR

	for (uint16_t i = 0; string[i] != '\0'; i++)					//提取每一位字符进行转换
	{
		if (string[i] < '0' || string[i] > '9'			)//非数字字符为非法字符
			return FINGER_ERR;							//返还ERR

		num = (uint16_t)(num * 10u + (uint16_t)(string[i] - '0'));		//每位字符减去'0'即为他们自身的十六进制，转换一位后乘10以进位
		if (num > max_num)//判断转换后的数字是否超出允许范围
			return FINGER_OVERFLOW;//返还 OVERFLOW
	}
	*int_number = num;										//将得到的结构传回给int_number
	return FINGER_OK;										//返还 OK
}

/**
  * @brief 对接收到的字符串进行合法性判断
  * @param string 字符串
  * @param string_length 字符串长度
  * @retval finger_result_t
  */
static finger_result_t Fingerprint_ReadStr(const uint8_t *string, const uint16_t string_length)
{
	if (string == NULL || string_length < 2U || string[0] == '\0')		//判断字符串是否指针为空或字符串长度小于2(包含结束符，字符串长至少为2)或字符串无内容
		return FINGER_ERR;								//返还 ERR

	for (uint16_t i = 0; string[i] != '\0'; i++)		//读取每一位字符
	{
		if (string[i] < 0x20U || string[i] > 0x7EU)		//判断是否超出可打印字符范围
			return FINGER_ERR;							//返还 ERR
		if ((uint16_t)(i + 1U) >= string_length)		//判断字符是否超出长度限制
			return FINGER_OVERFLOW;						//返还 ERR
	}
	return FINGER_OK;
}
/**
  * @brief 指纹录入失败重试的标志位更新
  * @param get_image_retry	指纹识别已尝试次数
  * @param other_retry	其他已尝试次数
  * @param char_buffer_id	指纹特征缓冲区
  * @return None
  */
static void Fingerprint_EnrollRetry(uint8_t *get_image_retry, uint8_t *other_retry,uint8_t *char_buffer_id)
{
	*get_image_retry = 0U;	//指纹识别尝试次数重置
	(*other_retry)++;		//其他情况尝试次数增加
	printf("ENROLL: Please try again. Last %d times\r\n", 5 - *other_retry);//打印提示: 剩余尝试次数
	*char_buffer_id = AS608_CHAR_BUF1;//设置特征缓冲区为缓冲区1，重头录入指纹
}


/**
  * @brief  录入指纹，将指纹相关信息存入指纹映射表项后，将信息写入as608 记事本flash中
  * @param  page_id 要存入的位置，范围 1-1024
  * @retval as608_ack_t
  * @note	指纹录入是原子操作，所以在函数内部循环。
  */
as608_ack_t Fingerprint_Enroll(uint16_t page_id)
{
	uint32_t start_time = 0;			//录入程序开始时间
	uint32_t samefinger_time = 0;		//手指未抬起时间
	uint32_t same_finger_flag = 0;		//手指是否抬起标志位，0 抬起，1 未抬起
	finger_step_t step = FINGER_STEP_IMG;	//指纹录入状态机状态
	as608_ack_t ack = AS608_ACK_OK;		//as608确认码
	uint8_t get_image_retry = 0;		//获取指纹图像错误次数(每次录入重置)
	uint8_t other_retry = 0;			//其他错误次数
	uint8_t char_buffer_id = AS608_CHAR_BUF1;	//缓冲区id
	uint8_t got_image_flag = 0;			//图像已获取标志位
	uint16_t score = 0;					//两次指纹匹配得分


	printf("ENROLL: Please put Your Finger.\r\n");		//打印提示: 将手指放置在感应器上
	start_time = HAL_GetTick();							//开始超时计时

	while (HAL_GetTick() - start_time < ENROLL_TIMEOUT)//超时30s，自动退出该程序
	{
		

		if (get_image_retry > 5U || other_retry > 5U)	//错误次数是否超过5次
		{
			printf("ENROLL: Retry too many times.\r\n");	//打印提示: 错误过多，退出程序返回菜单
			break;
		}

		switch (step)		//指纹录取状态机。获取图像->提取特征值->获取第二次指纹->提取特征值->匹配两次特征值->存入flash
		{
			/*从传感器上读入图像存于图像缓冲区*/
			case FINGER_STEP_IMG:
			{
				ack = AS608_GetImage();//获取指纹图像
				/* 手指抬起判断 */
				if (ack == AS608_ACK_NO_FINGER && same_finger_flag == 1U)	//感应器上无手指时，先前是否处于手指未抬起状态
					same_finger_flag = 0U;	//置手指抬起位为已抬起

				if (same_finger_flag == 1U)	//如果手指未抬起
				{
					printf("ENROLL: Same finger detected. Please up your finger.\r\n");//打印提示: 请抬起手指
					if (HAL_GetTick() - samefinger_time > ENROLL_TIMEOUT)//30s超时判断
					{
						printf("ENROLL: Same finger detected. Timeout Return.\r\n");//打印提示: 检测到手指未抬起超时返回
						return AS608_ACK_FINGER_STILL;	//返还 FINGER_STILL
					}
					continue;//等待抬起
				}

				/* 手指已抬起 */
				same_finger_flag = 0U;	//重置手指抬起位为已抬起
				if (ack == AS608_ACK_OK) //应答成功
				{
					get_image_retry = 0U;	//清除获取图像失败次数
					got_image_flag = 1U;	//置获取图像标志位为成功
					step = FINGER_STEP_CHAR;//进入下一个状态
					samefinger_time = HAL_GetTick();//重置计时
				}
				else if (ack == AS608_ACK_NO_FINGER)//检测器无手指
				{
					/* 第一次采图前 10 秒没放手指才超时。两次按压之间的抬手不能算超时 */
					if (got_image_flag == 0U && HAL_GetTick() - start_time > ENROLL_SAMEFINGER_TIMEOUT)//超时10s，同时始终没有获取到指纹图像
					{
						printf("ENROLL: Wait finger timeout.\r\n");//打印提示: 等待手指放置超时
						return AS608_ACK_NO_FINGER;	//返还NO_FINGER
					}
				}
				else//应答失败
				{
					samefinger_time = HAL_GetTick();	//重置计时
					same_finger_flag = 1U;	//标志手指未抬起
					printf("ENROLL: GetImage Result:");	//打印提示: 错误原因
					Fingerprint_PrintAck(ack);
					get_image_retry++;//尝试次数+1
					printf("ENROLL: Please Try again.Left %d/5.\r\n", 5 - get_image_retry);//打印提示: 请重试，剩余N次机会
					continue;
				}
				break;
			}
			/*根据原始图像生成指纹特征存于CharBuffer1或CharBuffer2*/
			case FINGER_STEP_CHAR:
			{
				/* 生成特征后不能再发 GetImage，否则刚生成的特征会被模块作废 */
				ack = AS608_GenChar(char_buffer_id);	//生成指纹特征，并返还应答
				printf("ENROLL: GenChar Result:");		//打印提示:特征生成结果
				Fingerprint_PrintAck(ack);

				if (ack == AS608_ACK_OK && char_buffer_id == AS608_CHAR_BUF1)	//初次录入的指纹是否生成特征成功
				{
					printf("ENROLL: Please lift finger, then put Second Time.\r\n");	//打印提示: 
					step = FINGER_STEP_IMG;				//返回获取指纹图像状态
					char_buffer_id = AS608_CHAR_BUF2;	//设置特征保存缓冲区为缓冲区2
					same_finger_flag = 1U;				//标志手指未抬起
				}
				else if (ack == AS608_ACK_OK && char_buffer_id == AS608_CHAR_BUF2)	//第二次录入的指纹是否生成特征成功
				{
					step = FINGER_STEP_MATCH;	//进入特征匹配阶段
				}
				else//特征生成失败
				{
					Fingerprint_EnrollRetry( &get_image_retry, &other_retry, &char_buffer_id); //重置尝试次数和各标志位
					step = FINGER_STEP_IMG;//返回获取图像处重试
				}
				break;
			}
			/*精确比对CharBuffer1与CharBuffer2中的特征文件*/
			case FINGER_STEP_MATCH://特征值比对状态
			{
				ack = AS608_Match(&score);	//比对特征缓冲区1和2的特征值
				printf("ENROLL: Match Result:");//打印结果
				Fingerprint_PrintAck(ack);
				if (ack == AS608_ACK_OK)//比对是否成功
				{
					step = FINGER_STEP_MERGE;//合并特征值
				}
				else
				{
					Fingerprint_EnrollRetry( &get_image_retry, &other_retry, &char_buffer_id); //重置尝试次数和各标志位
					step = FINGER_STEP_IMG;//返回获取图像处重试
				}
				break;
			}
			/*CharBuffer1 与 CharBuffer2 中的特征文件合并生成模板存于 CharBuffer2*/
			case FINGER_STEP_MERGE:
			{
				ack = AS608_RegModel();		//合并特征文件并生成模板
				printf("ENROLL: RegModel Result:");//打印结果
				Fingerprint_PrintAck(ack);
				if (ack == AS608_ACK_OK)
				{
					step = FINGER_STEP_STORE; //进入指纹储存状态
				}
				else
				{
					Fingerprint_EnrollRetry(&get_image_retry, &other_retry, &char_buffer_id); //重置尝试次数和各标志位
					step = FINGER_STEP_IMG;//返回获取图像处重试
				}
				break;
			}
			/*将特征缓冲区中的文件储存到flash指纹库中*/
			case FINGER_STEP_STORE:
			{
				for (uint8_t store_try = 0U; store_try < 3U; store_try++)	//3次存储机会，失败重试
				{
					ack = AS608_StoreChar(AS608_CHAR_BUF1, page_id);	//存储特征值
					printf("ENROLL: Store Result:");//打印提示结果
					Fingerprint_PrintAck(ack);
					if (ack == AS608_ACK_OK)	//返还指纹录入结果
						return AS608_ACK_OK;
				}
				if (ack == AS608_ACK_FLASH_ERR)	//是否存储失败
					printf("ENROLL: Flash write failed. Clear the library, then enroll again.\r\n");//打印存储失败提示

				Fingerprint_EnrollRetry(&get_image_retry, &other_retry, &char_buffer_id); //重置尝试次数和各标志位
				step = FINGER_STEP_IMG;//返回获取图像处重试
				break;
			}
			default:
			{
				Fingerprint_EnrollRetry(&get_image_retry, &other_retry, &char_buffer_id); //重置尝试次数和各标志位
				step = FINGER_STEP_IMG;//返回获取图像处重试
				break;
			}
		}
	}

	if (ack == AS608_ACK_OK)
		ack = AS608_ACK_ENROLL_FAIL;
	return ack;			//返还指纹录入结果
}
/**
  * @brief 将整个指纹信息列表更新到as608的记事本flash中
  * @param fpmap 信息列表的头指针
  * @retval as608_ack_t
  */
as608_ack_t AS608_StoreFPMap(const finger_map_t *fpmap)
{
	uint8_t note_buf[32];		//指纹映射表项缓冲区
	as608_ack_t ack = AS608_ACK_OK;	//确认码

	for (uint8_t i = 0; i < FINGER_MAP_LIMIT; i++)	//循环储存每个指纹的信息
	{
		const size_t copy_len = sizeof(finger_map_t);		//结构体长度
		memset(note_buf, 0, sizeof(note_buf));				//初始化缓冲数组
		memcpy(note_buf, &fpmap[i], copy_len);				//转存一个指纹的信息
		ack = AS608_WriteNote(i, note_buf);					//写入as608记事本
		if (ack != AS608_ACK_OK)							//是否成功
			return ack;
	}
	return AS608_ACK_OK;
}
/**
  * @brief 获取as608的记事本flash中整个指纹映射表项的信息
  * @param fpmap 信息列表的头指针
  * @retval as608_ack_t
  */
void AS608_GetFPMap(finger_map_t *fpmap)
{
	uint8_t note_buf[32];// AS608 记事本单页固定 32 字节接收缓冲区

	for (uint8_t i = 0; i < FINGER_MAP_LIMIT; i++)		// 遍历读取每一页记事本中的指纹信息
	{
		const size_t copy_len = sizeof(finger_map_t);	// 按单条映射结构体大小拷贝，防止超出结构体内存边界
		memset(note_buf, 0, sizeof(note_buf));			// 每次读取前清零缓冲区，避免残留上一页数据
		AS608_ReadNote(i, note_buf);					// 读取第 i 页记事本原始数据
		memcpy(&fpmap[i], note_buf, copy_len);			// 将记事本数据填入对应的指纹映射表项
	}
}
/**
  * @brief 更新单一指纹映射表项
  * @param page 要存入的页号
  * @param finger_name	指纹名字
  * @param used	该页被使用状况
  * @retval as608_ack_t
  */
static as608_ack_t Fingerprint_Store_Fingerprint(const uint8_t page, const uint8_t *finger_name, const uint8_t used)
{
	uint8_t note_buf[32] = {0};		// AS608 记事本单页固定 32 字节发送缓冲区
	const size_t copy_len = sizeof(finger_map_t);	////结构体长度
	as608_ack_t ack = AS608_ACK_OK;	//确认码

	s_finger_map[page].used = used;			//将使用情况更新到指纹映射表项
	s_finger_map[page].page_id = page + 1;	//将指纹id(指纹映射表i范围1-16)更新到指纹映射表项
	memset(s_finger_map[page].name, 0, sizeof(s_finger_map[page].name));//清零缓冲区，避免残留上一页数据
	strncpy((char *)s_finger_map[page].name, (const char *)finger_name, sizeof(s_finger_map[page].name));//将指纹名称更新到指纹映射表项
	memcpy(note_buf, &s_finger_map[page], copy_len); //将更新的指纹表项信息转存到发送缓冲区

	ack = AS608_WriteNote(page, note_buf);	//写入as608记事本
	if (ack == AS608_ACK_OK)	//判断是否写入成功
		printf("ENROLL:%s stored in PageID=%u.\r\n", (const char *)s_finger_map[page].name, s_finger_map[page].page_id);
	return ack;	//返回应答
}


/**
  * @brief 获取指纹库的有效模板个数
  * @param valid_n 读到的有效模板个数
  * @return None
  */
void Fingerprint_Get_ValidTempletenum(uint16_t *valid_n)
{
	AS608_ValidTempletenum(valid_n);
}

/**
  * @brief 读取录入模板的索引表
  * @return None
  */
void Fingerprint_ReadIndexTable(void)
{
	uint8_t index_table[32] = {0};		//接收缓冲

	const as608_ack_t ack = AS608_ReadIndexTable(0, index_table);	//读取第0页 的256个模板

	printf("ENROLL: ReadIndexTable Result:");	//打印结果
	Fingerprint_PrintAck(ack);
	if (ack != AS608_ACK_OK)		//是否读取成功
		return;

	for (uint8_t i = 0; i < 2; i++)			//本程序指纹存取上限为16，2位字节就能表示，所以仅打印前2位信息
	{
		printf("Page %d: ", i);
		for (uint8_t j = 0; j < 8; j++)		//遍历字节中的每一位
			printf("%u ", (index_table[i] >> j) & 1U);	//打印每一位的值，0为有模板，1为无模板
		printf("\r\n");
	}
}

/**
  * @brief 将指纹映射表项全部跟新到flash中再读出
  * @param fpmap 指纹映射表项指针
  * @return None
  */
static void Fingerprint_Menu_UpdatedFPMap(finger_map_t *fpmap)
{
	const as608_ack_t ack = AS608_StoreFPMap(fpmap);	//存指纹映射表项
	if (ack != AS608_ACK_OK)		//是否成功
	{
		printf("StoreFPMap failed: ");		//打印结果
		Fingerprint_PrintAck(ack);
		return;
	}
	AS608_GetFPMap(fpmap);	//读取指纹映射表项
}


/**
  * @brief  匹配指纹，显示匹配结果
  * @return None
  * @note 流程类似于录入指纹，为原子操作，完成或失败前不会跳回外部状态机，超时在内部完成。
  *
  */
void Fingerprint_Menu_Match(void)
{
	as608_ack_t ack;		//应答
	uint16_t page_id;		//要存入的指纹的id号
	uint16_t match_score;	//匹配得分
	uint32_t timeout = 0;	//超时计时

	printf("Please put your finger to match.\r\n");		//打印提示
	timeout = HAL_GetTick();							//超时计时开始
	while (1)
	{
		ack = (as608_ack_t)AS608_GetImage();			//获取指纹图像
		if (ack == AS608_ACK_OK)						//判断是否获取成功
			break;
		else if (ack == AS608_ACK_NO_FINGER)			//未放手指
		{
			if (HAL_GetTick() - timeout > MATCH_TIMEOUT)		//计时等待放置手指
			{
				printf("Match: Wait finger timeout.\r\n");		//打印提示，未放置超时
				return;									//退回主菜单
			}
		}
		else//获取异常
		{
			printf("Match: Get Finger Print Fail. Return.\r\n");//打印异常原因
			Fingerprint_PrintAck(ack);
			return;//退回主菜单
		}
	}

	if ((as608_ack_t)AS608_GenChar(AS608_CHAR_BUF1) != AS608_ACK_OK) //是否成功生成特征值
	{
		printf("Match: Genchar Fail.Return.\r\n");
		return;
	}

	if ((as608_ack_t)AS608_Search(AS608_CHAR_BUF1, 0x00, AS608_PAGE_MAX + 1, &page_id,
										&match_score) != AS608_ACK_OK)//是否在库中搜索到该指纹
	{
		printf("Match: Finger Search Fail.Return.\r\n");
		return;
	}
	if (ack == AS608_ACK_OK)		//成功搜索到指纹
	{
		printf("Match: Match. PageID=%u Score=%u\r\n", page_id+1, match_score);	//返还指纹的id和匹配得分
	}
	else
	{
		printf("Match: Not Match.\r\n");		//打印提示，失败原因
		Fingerprint_PrintAck(ack);
	}
}

/**
  * @brief  清除指纹库
  * @return None
  */
void Fingerprint_Menu_Clear(void)
{
	const as608_ack_t ack = (as608_ack_t)AS608_EmptyDb();	//清除指纹库
	if (ack == AS608_ACK_OK)								//是否清除成功
		printf("Clear All Fingerprints Success.\r\n");
	else
		printf("Clear All Fingerprints Fail.\r\n");
}
/**
  * @brief 指纹唤醒。在感应器上放手指纹即开始搜索指纹库进行匹配
  * @return None
  */
finger_menu_t FingerPrint_Menu_Wakeup(void)
{
	uint16_t page;		//指纹id
	uint16_t match_score;	//匹配得分

	as608_ack_t ack = (as608_ack_t)AS608_GetImage();		//获取感应器指纹图片

	if (ack != AS608_ACK_OK)			//获取失败
	{
		printf("WAKEUP: Get Finger Print Fail. Return.\r\n");		//打印提示
		return FINGER_MENU_START;
	}
	else if (ack == AS608_ACK_OK)		//获取成功
	{
		ack = (as608_ack_t)AS608_GenChar(AS608_CHAR_BUF1);	//生成特征值
		if (ack != AS608_ACK_OK)		//生成失败
		{
			printf("WAKEUP: Genchar Fail.Return.\r\n");		//打印提示
			return FINGER_MENU_START;
		}
		else if (ack == AS608_ACK_OK)	//生成成功
		{
			ack = (as608_ack_t)AS608_Search(AS608_CHAR_BUF1, 0x00,	//在指纹库中搜索指纹
				AS608_PAGE_MAX + 1, &page, &match_score);
			if (ack != AS608_ACK_OK)		//查找失败
			{
				printf("WAKEUP: Not Match.Search Result: ");
				Fingerprint_PrintAck(ack);
			}
			else if (ack == AS608_ACK_OK)	//查找成功，打印指纹在库中的id和匹配得分
			{
				const uint16_t page_id = page + 1;
				printf("WAKEUP: Match. PageID=%u Score=%u\r\n", page_id, match_score);
			}
		}
	}
	return FINGER_MENU_START;
}
/**
  * @brief 应用层的指纹录入，包含指纹名称输入、指纹录入、指纹映射表项更新
  * @retval finger_menu_t
  */
static finger_menu_t FingerPrint_Menu_Enroll(void)
{
	static uint8_t sl_wrong_times = 0;		//错误输入次数
	static uint8_t name[CH340_RX_SIZE];//字符接收缓冲
	static uint8_t sl_tick_start_flag = 0;//开始计时标志位
	static uint32_t sl_tick_start = 0;//计时
	uint8_t page = 0;//指纹存储页号 及 指纹映射项表空置页

	/*  合法性检查  */
	if (sl_wrong_times >= 5)		//失败次数超过5次，退出录入
	{
		printf("ENROLL: Wrong too much times.return to start menu.\r\n");
		sl_tick_start_flag = 0;//重置开始计时标志位
		return FINGER_MENU_START;//回到指纹程序起始状态
	}

	for (page = 0; page < FINGER_MAP_LIMIT; page++)//搜索指纹映射项表空置项
	{
		if (s_finger_map[page].used == 0)//查找到空置项停止(此时page为控制项的下标)
			break;
	}

	if (page >= FINGER_MAP_LIMIT)//下标超出指纹表项允许范围
	{
		printf("ENROLL:Fingerprint store filled.\r\n");//打印提示
		sl_tick_start_flag = 0;//重置开始计时标志位
		return FINGER_MENU_START;//回到指纹程序起始状态
	}

	/*  指纹名输入  */
	if (sl_tick_start_flag == 0)	//未开始计时
	{
		sl_tick_start_flag = 1;	//计时标志位置位，表明计时开始
		sl_tick_start = HAL_GetTick();//获取当前系统时间
		printf("ENROLL:Please input fingerprint the stored name.\r\n");//打印提示
	}

	const ch340_rxsta_t read_status = CH340_ReadStr(name, CH340_RX_SIZE);//获取串口输入
	if (read_status == CH340_RX_NO_DATA)	//串口无输入
	{
		if (HAL_GetTick() - sl_tick_start > MENU_WAIT_CHOICE)//等待30s
		{
			printf("ENROLL:Input name timeout.Return to start menu.\r\n");//打印提示，超时返回菜单
			sl_tick_start = 0;	//重置计时
			sl_tick_start_flag = 0;//重置开始计时标志位
			return FINGER_MENU_START;//回到指纹程序起始状态
		}
		return FINGER_MENU_ENROLL;//回到指纹录入状态
	}

	if (read_status != CH340_RX_OK ||				//未接收到字符串或字符串非法
	    Fingerprint_ReadStr(name, FINGER_NAME_MAX_LEN) != FINGER_OK)
	{
		sl_wrong_times++;		//输入错误次数+1
		printf("ENROLL:Enter error,please try again. Last %d time\r\n",5-sl_wrong_times);//打印提示，重试
		return FINGER_MENU_ENROLL;//回到指纹录入状态
	}

	/*  指纹映射表项存入  */
	if (Fingerprint_Enroll(page) == AS608_ACK_OK)		//指纹录入成功
	{
		Fingerprint_Store_Fingerprint(page, name, 1);//将该指纹映射表项信息保存至flash
	}
	else//录入失败
	{
		printf("ENROLL:Enroll failed.\r\n");//打印失败提示
	}

	sl_tick_start_flag = 0;//重置开始计时标志位
	return FINGER_MENU_START;//回到指纹程序起始状态
}

/**
  * @brief  读有效模板个数，并显示映射表有效位
  * @retval finger_menu_t
  */
finger_menu_t Fingerprint_Menu_ShowFPList(void)
{
	uint8_t shown = 0;	//项表已显示数

	Fingerprint_ReadIndexTable();//读取录入模板的索引表
	for (uint16_t i = 0; i < FINGER_MAP_LIMIT; i++)//循环读取每一项
	{
		if (s_finger_map[i].used == 0)//项表未被使用者则跳过
			continue;
		printf("ShowfpLib:PageID=%d Name=%s,used: %d\r\n", s_finger_map[i].page_id, (const char *)s_finger_map[i].name, s_finger_map[i].used);//打印项表信息
		shown++;//项表显示数++
	}
	if (shown == 0)//项表显示数为
		printf("ShowfpLib:No fingerprint stored.\r\n");//打印提示，项表为空

	return FINGER_MENU_HOME;//回到状态机菜单状态
}
/**
  * @brief  删除表项及指纹库中的指纹
  * @retval finger_menu_t
  */
finger_menu_t Fingerprint_Menu_Delete(void)
{
	static uint8_t sl_delete_string[16] = {0};	//串口接收缓冲区
	static uint8_t sl_delete_tick_start_flag = 0;//开始计时标志位
	static uint32_t sl_delete_tick_start = 0;//计时
	uint16_t delete_page_id = 0;//要删除的指纹id
	as608_ack_t ack = AS608_ACK_OK;//应答

	if (sl_delete_tick_start_flag == 0)	//未开始计时，即第一次进入函数
	{
		printf("Delete: Please input the ID you want to delete.\r\n");//打印提示，输入要删除的指纹的id
		sl_delete_tick_start_flag = 1;//计时开始
		sl_delete_tick_start = HAL_GetTick();//获取当前系统时间
	}

	if (sl_delete_tick_start_flag == 1 && HAL_GetTick() - sl_delete_tick_start > DELETE_TIMEOUT)//开始计时且超过30s
	{
		printf("Delete:Timeout, return to menu.\r\n");	//打印提示
		sl_delete_tick_start_flag = 0;//重置计时开始标志位
		sl_delete_tick_start = 0;//重置计时
		return FINGER_MENU_START;//回到状态机起始置位状态
	}

	const ch340_rxsta_t read_status = CH340_ReadStr(sl_delete_string, sizeof(sl_delete_string));//接收串口输入，获取id
	if (read_status == CH340_RX_NO_DATA)//未接收到数据，等待接收
	{
		return FINGER_MENU_DELETE;//回到删除状态
	}
	else if (read_status == CH340_RX_OK)//接收到数据
	{
		if (Fingerprint_ChoiceNum(sl_delete_string, &delete_page_id, FINGER_MAP_LIMIT, 0) != FINGER_OK)//接收到的数据非法，回到菜单
		{
			sl_delete_tick_start_flag = 0;//重置计时开始标志位
			sl_delete_tick_start = 0;//重置计时
			return FINGER_MENU_START;//回到状态机起始置位状态
		}
		const uint8_t page = (uint8_t)(delete_page_id - 1U);	//页号等于id-1
		if (page >= FINGER_MAP_LIMIT || s_finger_map[page].used == 0)//页号非法或该页未被使用
		{
			printf("Delete: PageID=%d not found.\r\n", delete_page_id);//打印提示，无法找到该指纹
			sl_delete_tick_start_flag = 0;//重置计时开始标志位
			sl_delete_tick_start = 0;//重置计时
			return FINGER_MENU_START;//回到状态机起始置位状态
		}
		/* 指纹存在 */
		ack = AS608_DeleteChar(page, 1);	//删除指纹库中的该指纹
		if (ack == AS608_ACK_OK)//删除成功
		{
			memset(&s_finger_map[page], 0, sizeof(s_finger_map[page]));	//清除指纹映射表中该id信息
			printf("Delete: Delete PageID=%d Succeed.\r\n.", delete_page_id);//打印提示
		}
		else//删除失败
			printf("Delete: Delete PageID=%d failed.\r\n.", delete_page_id);//打印提示
		(void)Fingerprint_Store_Fingerprint(page, s_finger_map[page].name, 0);//将指纹映射表最新信息写入flash
	}
	sl_delete_tick_start_flag = 0;//重置计时开始标志位
	sl_delete_tick_start = 0;//重置计时
	return FINGER_MENU_START;//回到状态机起始置位状态
}

static const char realpwd[7]="123456";

/**
  * @brief  指纹系统UI
  * @return None
  * @note 部分功能封装，唤醒识别无法封装，在UI内部
  */
void Fingerprint_UI(void)
{
	static uint8_t sl_string[CH340_RX_SIZE];	//接收串口输入
	static uint32_t sl_release_tick;//抬手时间，用于消抖
	uint16_t choice = 0;//选项



	uint8_t pwd[100];
	const uint8_t pwd_len=6;
	MatrixKey_ReadPwd(pwd, pwd_len);

	if (strcmp(realpwd,(const char *)pwd)==0)
	{
		printf("PWD=%s,Door Open\r\n",(const char *)pwd);
	}

	AS608_GetFPMap(s_finger_map);	//获取最新的指纹映射表信息
	/*-------- 矩阵按键唤醒 ------*/
	if (Get_pcf8574_int_flag()==1)
	{
		Set_pcf8574_int_flag(0);
	}

	/*-------- 指纹唤醒放手消抖 ------*/
	/* Get_finger_arm和Set_finger_arm分别读取和设置finger_arm的状态，用于锁定放手、抬手状态。
	*  finger_arm = 0时，处于放手后的识别状态，期间不允许新的读写，直到抬手判定成功才置位为 1，
	*  开启下一次放手判定
	**/
	if (Get_finger_arm() == 1 && AS608_Wakeup_Status == AS608_IT_WAKEUP)//非持续按下且感应器感应到有手值被唤醒
	{
		if (HAL_GPIO_ReadPin(GPIOB, AS608_INT_Pin) != GPIO_PIN_SET)	//感应器有手指但 INT为低电平
		{
			AS608_Wakeup_Status = AS608_IT_SLEEP;	//置状态为睡眠
			s_press_tick = 0;//按压时间重置
			s_press_start_flag = 0;//按压标志位重置为未开始按压
			return;//返还
		}
		if (s_press_start_flag == 0)//初次按压
		{
			s_press_tick = HAL_GetTick();//开始计时
			s_press_start_flag = 1;//按压已开始
			return;
		}
		if (HAL_GetTick() - s_press_tick < WAKEUP_FINGERPRESS_TIMEOUT)//按压时间小于3ms
			return;//返回，循环检查
		//按压持续3ms，判定为正常按压而非噪音或抖动导致的误触
		Set_finger_arm(0);//设置状态为按压状态，不允许新的信号
		s_menu = FingerPrint_Menu_Wakeup();//执行唤醒后的指纹匹配


		AS608_Wakeup_Status = AS608_IT_SLEEP;	//置状态为睡眠
		s_press_tick = 0;//按压时间重置
		s_press_start_flag = 0;//按压标志位重置为未开始按压
		return;
	}

	/*-------- 指纹唤醒抬手消抖 ------*/
	if (Get_finger_arm() == 0 && s_menu != FINGER_MENU_WAKEUP)	//为按压状态且状态机状态非唤醒状态，说明已执行完唤醒匹配
	{
		if (HAL_GPIO_ReadPin(GPIOB, AS608_INT_Pin) == GPIO_PIN_SET)//若唤醒接口INT为高电平，说明手指还未抬起
			sl_release_tick = HAL_GetTick();//更新计时
		else if (HAL_GetTick() - sl_release_tick >= WAKEUP_FINGERLOOSEN_TIMEOUT)//INT为低电平，低电平保持1ms则判定为抬手
			Set_finger_arm(1);//重置标志位，重新接收新的唤醒
		return;
	}

	/*-------- 主菜单UI ------*/
	switch (s_menu)
	{
	case FINGER_MENU_WAKEUP:	//唤醒状态
		{
			s_menu = FingerPrint_Menu_Wakeup();
			break;
		}
	case FINGER_MENU_START:		//显示主菜单状态
		{
			Fingerprint_Menu_ShowMenu();//打印菜单
			AS608_Wakeup_Status = AS608_IT_SLEEP;

			s_menu = FINGER_MENU_HOME;
			break;
		}
	case FINGER_MENU_HOME:		//主菜单
		{
			if (AS608_Wakeup_Status == AS608_IT_WAKEUP)		//接收到唤醒信号
			{
				s_menu = FINGER_MENU_WAKEUP;//设置状态机状态为唤醒状态
				return;
			}

			ch340_rxsta_t read_status = CH340_ReadStr(sl_string, CH340_RX_SIZE);		//接收串口发来的选项
			if (read_status == CH340_RX_OK)//接收成功
			{
				const finger_result_t choice_state = Fingerprint_ChoiceNum(sl_string, &choice, FINGER_MENU_END,
																	FINGER_MENU_START);//转换字符串为合法整形
				if (choice_state == FINGER_OK)//转换成功，选择合法
				{
					s_menu = (finger_menu_t)(choice + 1U);	//设置状态机状态为对应状态
				}
				else if (choice_state == FINGER_OVERFLOW)//选项超出范围
				{
					printf("The Choice is between 1 and %d. Please input again.\r\n", FINGER_MENU_END);//打印提示
					s_menu = FINGER_MENU_START;//设置状态机状态为唤显示主菜单状态
				}
			}
			else if (read_status != CH340_RX_NO_DATA)//接收异常
			{
				printf("Choice Error. Please input again.\r\n");//打印提示
			}
			return;
		}
	case FINGER_MENU_ENROLL://指纹录入状态
		{
			s_menu = FingerPrint_Menu_Enroll();
			return;
		}
	case FINGER_MENU_MATCH://指纹匹配状态
		{
			Fingerprint_Menu_Match();
			s_menu = FINGER_MENU_START;
			return;
		}
	case FINGER_MENU_DELETE://指纹删除状态
		{
			s_menu = Fingerprint_Menu_Delete();
			return;
		}
	case FINGER_MENU_CLEAR://清除某一指纹信息状态
		{
			Fingerprint_Menu_Clear();//清除指纹库内的指纹
			memset(s_finger_map, 0, sizeof(s_finger_map));//清除指纹映射列表的信息
			printf("Clear: All fingerprints cleared.\r\n");//打印提示
			AS608_StoreFPMap(s_finger_map);//将最新的指纹映射表信息保存到flash中
			s_menu = FINGER_MENU_START; //状态机状态回到显示菜单
			return;
		}
	case FINGER_MENU_LIST://显示指纹库、指纹库有效模板数和指纹映射表信息
		{
			uint16_t valid_n = 0;

			Fingerprint_Menu_ShowFPList();	//显示指纹库
			Fingerprint_Get_ValidTempletenum(&valid_n);//显示有效模板数和映射表
			printf("ValidTempletenum=%d.\r\n", valid_n);//打印有效模板数
			s_menu = FINGER_MENU_START;
			return;
		}
	case FINGER_MENU_UPDATE://将指纹映射表更新到flash中
		{
			printf("FingerMap updated.\r\n");//打印提示
			Fingerprint_Menu_UpdatedFPMap(s_finger_map);//更新映射表
			s_menu = FINGER_MENU_START;
			return;
		}
	default:
		break;
	}
}
