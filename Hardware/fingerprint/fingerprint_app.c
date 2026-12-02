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

static char ack_text[40];
typedef enum
{

	FINGER_MENU_START = 0x00,
	FINGER_MENU_HOME= 0x01,
	FINGER_MENU_ENROLL = 0x02,
	FINGER_MENU_MATCH = 0x03,
	FINGER_MENU_DELETE = 0x04,
	FINGER_MENU_LIST = 0x05,
	FINGER_MENU_CLEAR = 0x06,
	FINGER_MENU_WAKEUP = 0x07,
	FINGER_MENU_COUNT
}finger_menu_t;

static finger_map_t finger_map[FINGER_MAP_NUM]={0};




/* 把模块确认码打到调试串口 */
static void Fingerprint_PrintAck(as608_ack_t ack)
{
	strcpy(ack_text, AS608_AckStr(ack));
	printf("%s\r\n", ack_text);
}

//返回1024个存储位中，哪些位置存了手指，且存的是哪个手指

/**
  * @brief  录入指纹。两次生成特征后比对、合并，再写入 PageID
  * @param  PageID：要存入的位置，范围 0-1023
  * @retval 模块确认码。只有 AS608_ACK_OK 表示模板已写入指纹库
  */
as608_ack_t Fingerprint_Enroll(uint16_t PageID)
{
	uint32_t start_time = 0;
	finger_step_t step = FINGER_STEP_IMG;
	uint32_t samefinger_time = 0;

	as608_ack_t ack = AS608_ACK_OK;
	uint8_t GetImageRetry = 0, OtherRetry = 0;
	uint8_t CharBufferID = AS608_CHAR_BUF1;
	uint8_t got_image = 0;
	uint16_t Score = 0;
	uint32_t SameFinger = 0;

	printf("Please put Your Finger.\r\n");
	start_time = HAL_GetTick();



	while(HAL_GetTick() - start_time < 30000U)
	{
		if(GetImageRetry > 5U || OtherRetry > 5U)
		{
			printf("Retry too many times.\r\n");
			break;
		}

		switch(step)
		{
			case FINGER_STEP_IMG:
			{
				ack = AS608_GetImage();

				if(ack == AS608_ACK_NO_FINGER && SameFinger == 1U)
					SameFinger = 0U;

				if(SameFinger == 1U)
				{
					printf("Same finger detected. Please up your finger.\r\n");
					if(HAL_GetTick() - samefinger_time > 30000U)
					{
						printf("Same finger detected. Timeout Return.\r\n");
						return AS608_ACK_FINGER_STILL;
					}
					continue;
				}

				SameFinger = 0U;
				if(ack == AS608_ACK_OK)
				{
					printf("Image Get Success.\r\n");
					GetImageRetry = 0U;
					got_image = 1U;
					step = FINGER_STEP_CHAR;
					samefinger_time = HAL_GetTick();
				}
				else if(ack == AS608_ACK_NO_FINGER)
				{
					/* 第一次采图前 10 秒没放手指才超时。两次按压之间的抬手不能算超时 */
					if(got_image == 0U && HAL_GetTick() - start_time > 10000U)
					{
						printf("Wait finger timeout.\r\n");
						return AS608_ACK_NO_FINGER;
					}
				}
				else
				{
					samefinger_time = HAL_GetTick();
					SameFinger = 1U;
					printf("GetImage Result:");
					Fingerprint_PrintAck(ack);
					GetImageRetry++;
					printf("Please Try again.Left %d/5.\r\n", 5 - GetImageRetry);
					continue;
				}
				break;
			}
			case FINGER_STEP_CHAR:
			{
				/* 生成特征后不能再发 GetImage，否则刚生成的特征会被模块作废 */
				ack = AS608_GenChar(CharBufferID);
				printf("GenChar Result:");
				Fingerprint_PrintAck(ack);

				if(ack == AS608_ACK_OK && CharBufferID == AS608_CHAR_BUF1)
				{
					printf("Please lift finger, then put Second Time.\r\n");
					step = FINGER_STEP_IMG;
					CharBufferID = AS608_CHAR_BUF2;
					SameFinger = 1U;
				}
				else if(ack == AS608_ACK_OK && CharBufferID == AS608_CHAR_BUF2)
				{
					step = FINGER_STEP_MATCH;
				}
				else
				{
					GetImageRetry = 0U;
					OtherRetry++;
					step = FINGER_STEP_IMG;
					CharBufferID = AS608_CHAR_BUF1;
				}
				break;
			}
			case FINGER_STEP_MATCH:
			{
				ack = AS608_Match(&Score);
				printf("Match Result:");
				Fingerprint_PrintAck(ack);

				if(ack == AS608_ACK_OK)
				{
					step = FINGER_STEP_MERGE;
				}
				else
				{
					GetImageRetry = 0U;
					OtherRetry++;
					step = FINGER_STEP_IMG;
					CharBufferID = AS608_CHAR_BUF1;
				}
				break;
			}
			case FINGER_STEP_MERGE:
			{
				ack = AS608_RegModel();
				printf("RegModel Result:");
				Fingerprint_PrintAck(ack);
				if(ack == AS608_ACK_OK)
				{
					step = FINGER_STEP_STORE;
				}
				else
				{
					GetImageRetry = 0U;
					OtherRetry++;
					step = FINGER_STEP_IMG;
					CharBufferID = AS608_CHAR_BUF1;
				}
				break;
			}
			case FINGER_STEP_STORE:
			{
				uint8_t store_try;

				for(store_try = 0U; store_try < 3U; store_try++)
				{
					ack = AS608_StoreChar(AS608_CHAR_BUF1, PageID);
					printf("StoreChar Result:");
					Fingerprint_PrintAck(ack);
					if(ack == AS608_ACK_OK)
					{
						printf("Finger input success.Store in Pos %u\r\n", PageID);
						return AS608_ACK_OK;
					}
				}
				if(ack == AS608_ACK_FLASH_ERR)
					printf("Flash write failed. Clear the library, then enroll again.\r\n");

				GetImageRetry = 0U;
				OtherRetry++;
				step = FINGER_STEP_IMG;
				CharBufferID = AS608_CHAR_BUF1;
				break;
			}
			default:
			{
				step = FINGER_STEP_IMG;
				break;
			}
		}
	}

	if(ack == AS608_ACK_OK)
		ack = AS608_ACK_ENROLL_FAIL;
	return ack;
}
/**
  * @brief  匹配指纹，显示匹配结果
  * @param  none
  * @retval None
  */
void Fingerprint_Match(void)
{
	as608_ack_t ack;
	uint16_t PageID;
	uint16_t MatchScore;
	uint16_t Timeout=0;
	printf("Please put your finger to match.\r\n");
	Timeout=HAL_GetTick();
	while(1)
	{
		ack = (as608_ack_t)AS608_GetImage();
		if(ack==AS608_ACK_OK)	//获取到了指纹
			break;
		else if(ack==AS608_ACK_NO_FINGER)//感应器无手指放入
		{
			if(HAL_GetTick()-Timeout>30000)
			{
				printf("Wait finger timeout.\r\n");
				return;
			}
		}
		else//指纹录入出错
		{
			printf("Get Finger Print Fail. Return.\r\n");
			Fingerprint_PrintAck(ack);
			Timeout=0;
			return;
		}
	}


	if((as608_ack_t)AS608_GenChar(AS608_CHAR_BUF1)!=AS608_ACK_OK)
	{
		printf("Genchar Fail.Return.\r\n");
		return;
	}
	if((as608_ack_t)AS608_Search(AS608_CHAR_BUF1,0x00,AS608_PAGE_MAX+1,&PageID,&MatchScore)!=AS608_ACK_OK)
	{
		printf("Finger Search Fail.Return.\r\n");
		return;
	}
	if(ack==AS608_ACK_OK)
	{
		printf("Match. PageID=%u Score=%u\r\n", PageID, MatchScore);
	}
	else
	{
		printf("Not Match.\r\n");
		Fingerprint_PrintAck(ack);
	}
	return;
}
/**
  * @brief  删除指纹
  * @param  PageID：要删除的位置，范围：为0-1023
  * @retval None
  */
as608_ack_t Fingerprint_Delete(uint16_t PageID, uint16_t N)
{
	as608_ack_t ack;
	ack=(as608_ack_t)AS608_DeleteChar(PageID,N);
	if(ack==AS608_ACK_OK)
	{
		printf("Delete No%d to No%d Success.\r\n",PageID,PageID+N-1);
	}
	else
	{
		printf("Delete Fail.\r\n");
	}
	return ack;
}

void Fingerprint_Clear(void)
{
	as608_ack_t ack;
	ack=(as608_ack_t)AS608_EmptyDb();
	if(ack==AS608_ACK_OK)
	{
		printf("Clear All Fingerprints Success.\r\n");
	}
	else
	{
		printf("Clear All Fingerprints Fail.\r\n");
	}
}

/**
  * @brief  数字数组字符串转换为数字
  * @param  String：串口输入的需要转换的数字数组
  * @param  Number：转换后的数字
  * @retval FINGER_OK 转换成功； FINGER_ERR 转换失败； FINGER_OVERFLOW 超出范围
  */
finger_result_t Fingerprint_ChoiceNum(uint8_t *String, uint16_t *IntNumber,
											uint16_t MaxNum, uint16_t MinNum)
{
	uint16_t i;
	uint16_t num=0;

	if(String==NULL || IntNumber==NULL || String[0]=='\0')//空指针及空字符
		return FINGER_ERR;

	for(i=0;String[i]!='\0';i++)
	{
		if(String[i]<'0' || String[i]>'9')//避免非数字混入
			return FINGER_ERR;

		num=(uint16_t)(num*10u+(uint16_t)(String[i]-'0')); //x10后加，再x10，再加，再x10
		if(num>=MaxNum)	//超出范围
			return FINGER_OVERFLOW;
	}
	*IntNumber=num;
	return FINGER_OK;
}

finger_result_t Fingerprint_ReadStr(uint8_t *String, uint16_t StringLength)
{
	uint16_t i;

	if (String == NULL || StringLength < 2U || String[0] == '\0')
		return FINGER_ERR;

	for (i = 0; String[i] != '\0'; i++)
	{
		if (String[i] < 0x20U || String[i] > 0x7EU)
			return FINGER_ERR;
		if ((uint16_t)(i + 1U) >= StringLength)
			return FINGER_OVERFLOW;
	}
	return FINGER_OK;
}

/**
  * @brief  显示选项菜单
  * @param  none
  * @retval None
  */
static void Fingerprint_ShowMenu(void)
{
	printf("------------------ Menu Start ------------------\r\n");
	printf("1.Fingerprint Enter.\r\n");
	printf("2.Fingerprint Match.\r\n");
	printf("3.Fingerprint Delete.\r\n");
	printf("4.Fingerprint Review.\r\n");
	printf("5.Clear all fingerprints.\r\n");
	printf("6.Exit/Return.\r\n");
	printf("------------------ Menu End ------------------\r\n");
}





static finger_menu_t menu = FINGER_MENU_START;

static uint32_t press_tick;
static uint8_t press_timing;


finger_menu_t FingerPrint_Wakeup(void)
{
	as608_ack_t ack;
	uint16_t PageID;
	uint16_t MatchScore;

	ack = (as608_ack_t)AS608_GetImage();	//获取指纹图像

	if(ack!=AS608_ACK_OK)
	{
		printf("WAKEUP: Get Finger Print Fail. Return.\r\n");
		menu = FINGER_MENU_START;
		return menu;
	}
	else if(ack==AS608_ACK_OK)
	{
		ack = (as608_ack_t)AS608_GenChar(AS608_CHAR_BUF1);	//获取特征值
		if(ack!=AS608_ACK_OK)
		{
			printf("WAKEUP: Genchar Fail.Return.\r\n");
			menu = FINGER_MENU_START;
			return menu;
		}
		else if(ack==AS608_ACK_OK)
		{
			ack = (as608_ack_t)AS608_Search(AS608_CHAR_BUF1,0x00,	//搜索指纹
				AS608_PAGE_MAX+1,&PageID,&MatchScore);
			if(ack!=AS608_ACK_OK)
			{
				Fingerprint_PrintAck(ack);
				printf("WAKEUP: Not Match.\r\n");
			}
			else if(ack==AS608_ACK_OK)
			{
				printf("WAKEUP: Match. PageID=%u Score=%u\r\n", PageID, MatchScore);
			}
		}
	}
	return FINGER_MENU_START;//返回开始状态机，显示菜单，初始化标志位。
}

void AS608_ReadTable(uint16_t *IndexTable)
{
	as608_ack_t ack;
	ack=AS608_ReadIndexTable(1);
}

void Fingerprint_UI(void)
{

	static uint8_t tick_start_flag = 0;	//等待超时标志位，第一次进入操作后置位，退出该操作返回菜单时重置
	static uint8_t wrong_times=0;

	static uint32_t tick_start = 0;
	static uint8_t String[CH340_RX_SIZE];


	uint16_t delete_PageID=0;
	uint8_t name[FINGER_NAME_MAX_LEN] = {0};
	uint16_t Choice = 0;
	ch340_rxsta_t read_status;
	finger_result_t choice_state;




	/*------------------ 指纹唤醒放手消抖 --------------------------*/
	/* Get_finger_arm和Set_finger_arm分别读取和设置finger_arm的状态，用于锁定放手、抬手状态。
	*  finger_arm = 0时，处于反手后的识别状态，期间不允许新的读写，直到抬手判定成功才置位为1，
	*  开启下一次放手判定
	**/
	if(Get_finger_arm()==1 && AS608_Wakeup_Status==AS608_IT_WAKEUP)	//唤醒到识别之前都是AS608_IT_WAKEUP，所以要加个Get_finger_arm()==1的判定，来判定是手指最开始的放下
	{
		if (HAL_GPIO_ReadPin(GPIOB, AS608_INT_Pin) != GPIO_PIN_SET)	//低电平，无手指放上去
		{

			AS608_Wakeup_Status=AS608_IT_SLEEP;		//返回休眠状态
			press_tick=0;		//重置放置时间
			press_timing=0;		//重置放置时间开始标志位
			return;
		}
		if (press_timing==0)		//先前并未开始计时，则开始计时；避免重复循环刷新时间，使得计时永远被写入当下最新时间
		{
			press_tick=HAL_GetTick();//获取当下时间
			press_timing=1;		//开始计时标志位被置位
			return;
		}
		if (HAL_GetTick()-press_tick<300)	//如果按下时间小于30ms，反复进行判定
			return;
											//WAK串口高电平保持超过30ms，判断为手指按下
		Set_finger_arm(0);					//不读取下一个按下信号
		menu = FingerPrint_Wakeup();		//开始匹配指纹，更新状态机状态

		press_timing=0;						//重置放置时间
		press_tick=0;						//重置放置时间开始标志位
		AS608_Wakeup_Status=AS608_IT_SLEEP;	//返回休眠状态

		return;
	}
	/*------------------ 指纹唤醒抬手消抖 --------------------------*/
	static uint32_t release_tick;			//地电平保持时间

	if(Get_finger_arm()==0 && menu != FINGER_MENU_WAKEUP)		//指纹匹配完成且没有允许下一次放手
	{
		if (HAL_GPIO_ReadPin(GPIOB, AS608_INT_Pin) == GPIO_PIN_SET)	//高电平还没太守，就刷新开始时间
			release_tick=HAL_GetTick();
		else if (HAL_GetTick() - release_tick >= 100U)		//地电平超过10ms，判定抬手成功
			Set_finger_arm(1);								//允许下一次放手
		return;
	}

	/*------------------ 主菜单UI --------------------------*/
    switch (menu)
    {
    case FINGER_MENU_WAKEUP:
	    {
	    	menu=FingerPrint_Wakeup();
	    	break;
	    }
    case FINGER_MENU_START:
	    {
	    	Fingerprint_ShowMenu();

	    	tick_start_flag = 0;
	    	tick_start = 0;
	    	wrong_times=0;
	    	menu = FINGER_MENU_HOME;
		    break;
	    }
    case FINGER_MENU_HOME:
	    {
	    	if(AS608_Wakeup_Status==AS608_IT_WAKEUP)
	    	{
	    		tick_start=HAL_GetTick();

	    		menu = FINGER_MENU_WAKEUP;
	    		return;
	    	}

	    	read_status = CH340_ReadStr(String, CH340_RX_SIZE);
	    	if(read_status == CH340_RX_OK)
	    	{
	    		choice_state = Fingerprint_ChoiceNum(String, &Choice, FINGER_MENU_COUNT, FINGER_MENU_START);
	    		if(choice_state == FINGER_OK && Choice >= 1U && Choice <= 5U)
	    		{
	    			menu=(finger_menu_t)(Choice + 1U);
	    		}
	    		else if(choice_state == FINGER_OK && Choice == 6U)
	    		{
	    			menu = FINGER_MENU_START;
	    		}
	    		else
	    		{
	    			printf("Choice Error. Please input again.\r\n");
	    		}
	    	}
	    	else if(read_status != CH340_RX_NO_DATA)
	    	{
	    		printf("Choice Error. Please input again.\r\n");
	    	}

	    	return;
	    }
    case FINGER_MENU_ENROLL:
	    {
	    	uint8_t slot=0;

	    	if(wrong_times>5)
	    	{
	    		printf("enroll:Wrong too much times.return to start menu.\r\n");
	    		menu = FINGER_MENU_START;
	    		return;
	    	}

	    	for(slot=0 ; slot<FINGER_MAP_NUM; slot++)//查找空闲位
	    	{
	    		if(finger_map[slot].used==0)
	    			break;
	    	}

	    	if(slot>=FINGER_MAP_NUM)
	    	{
	    		printf("enroll:Fingerprint store filled.\r\n");
	    		menu = FINGER_MENU_START;
	    		return;
	    	}

	    	if(tick_start_flag == 0)
	    	{
	    		tick_start_flag=1;
	    		tick_start = HAL_GetTick();
	    		printf("enroll:Please input fingerprint the stored name.\r\n");
	    	}
	    	read_status = CH340_ReadStr(String, CH340_RX_SIZE);
	    	if(read_status == CH340_RX_NO_DATA)
	    	{
	    		if(HAL_GetTick()-tick_start>30000U)
	    		{
	    			printf("enroll:Input name timeout.return to start menu.\r\n");
	    			menu = FINGER_MENU_START;
	    		}
	    		return;
	    	}
	    	if(read_status != CH340_RX_OK ||
			   Fingerprint_ReadStr(String, FINGER_NAME_MAX_LEN) != FINGER_OK)
	    	{
	    		wrong_times++;
	    		printf("enroll:Enter error,please try again\r\n");
	    		return;
	    	}
	    	memset(name, 0, sizeof(name));
	    	memcpy(name, String, strlen((char *)String) + 1U);



	    	if (Fingerprint_Enroll(slot) == AS608_ACK_OK)
	    	{
	    		finger_map[slot].page_id = slot;
	    		finger_map[slot].used = 1U;
	    		memcpy(finger_map[slot].name, name, FINGER_NAME_MAX_LEN);
	    		printf("enroll:%s stored in PageID=%u.\r\n", finger_map[slot].name, slot);
	    	}
	    	else
	    	{
	    		printf("enroll:Enroll failed. PageID=%u not saved.\r\n", slot);
	    	}

	    	menu = FINGER_MENU_START;
	    	return;
	    }
    case FINGER_MENU_MATCH:
    	{
    		Fingerprint_Match();
    		menu=FINGER_MENU_HOME;
    		return;
    		break;
    	}
    case FINGER_MENU_DELETE:
	    {
	    	printf("Please input the ID you want to delete.\r\n");
	    	if(Fingerprint_ChoiceNum(String,&delete_PageID,FINGER_MENU_COUNT-1,FINGER_MENU_START)!=FINGER_OK)
	    		return;
	    	if(delete_PageID>=FINGER_MAP_NUM || finger_map[delete_PageID].used==0)
	    	{
	    		printf("PageID=%d not found.\r\n",delete_PageID);
	    		menu=FINGER_MENU_HOME;
	    		return;
	    	}

	    	if(Fingerprint_Delete(delete_PageID,1)!=AS608_ACK_OK)
	    	{
	    		menu=FINGER_MENU_HOME;
	    		return;
	    	}
	    	memset(&finger_map[delete_PageID],0,sizeof(finger_map[delete_PageID]));
	    	printf("PageID=%d deleted.\r\n",delete_PageID);
	    	menu=FINGER_MENU_HOME;
	    	return;
		    break;
	    }
    case FINGER_MENU_CLEAR:
	    {
	    	Fingerprint_Clear();
	    	memset(finger_map,0,sizeof(finger_map));
	    	printf("All fingerprints cleared.\r\n");
	    	menu=FINGER_MENU_HOME;
	    	return;
		    break;
	    }
    case FINGER_MENU_LIST:
	    {
	    	uint16_t i;
	    	uint8_t shown=0;
	    	for(i=0;i<FINGER_MAP_NUM;i++)
	    	{
	    		if(finger_map[i].used==0)
	    			continue;
	    		printf("PageID=%d Name=%s\r\n",finger_map[i].page_id,finger_map[i].name);
	    		shown++;
	    	}
	    	if(shown==0)
	    		printf("No fingerprint stored.\r\n");
	    	menu=FINGER_MENU_HOME;
	    	return;
		    break;
	    }
    default:
    	break;
    }





}
//
// Created by Administrator on 2026/12/2.
//
