#include "stm32f10x.h"                  // Device header

void MyCAN_Init(void)
{
	// 开启引脚时钟
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);	// 开启GPIOA的时钟
	
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_CAN1, ENABLE);	// 开启CAN外设时钟
	
	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;			// GPIO控制权交给CAN外设
	GPIO_InitStructure.GPIO_Pin =  GPIO_Pin_12;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA, &GPIO_InitStructure);
	
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;			// 上拉输入
	GPIO_InitStructure.GPIO_Pin =  GPIO_Pin_11;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA, &GPIO_InitStructure);
	
	// 配置测试模式
	CAN_InitTypeDef CAN_InitStructure;
	CAN_InitStructure.CAN_Mode = CAN_Mode_LoopBack;			// CAN外设测试模式 - 环回测试模式
	
	// 配置位时序 波特率 = 36M / 48 / (1 + 2 + 3) = 125k
	CAN_InitStructure.CAN_Prescaler = 48;					// 分频系数
	CAN_InitStructure.CAN_BS1 = CAN_BS1_2tq;
	CAN_InitStructure.CAN_BS2 = CAN_BS2_3tq	;
	CAN_InitStructure.CAN_SJW = CAN_SJW_2tq;
	
	// 可更改的配置参数
	CAN_InitStructure.CAN_NART = DISABLE;			 		// 自动重传
	CAN_InitStructure.CAN_TXFP = DISABLE;					// 邮箱发送顺序 ENABLE:先请求先发送 DISABLE:高优先级先发送
	CAN_InitStructure.CAN_RFLM = DISABLE;					// FIFO锁定 ENABLE:FIFO溢出时新报文丢弃 DISABLE:最后收到的报文被覆盖
	CAN_InitStructure.CAN_AWUM = DISABLE;					// 自动唤醒 ENABLE:自动唤醒 DISABLE:手动唤醒
	CAN_InitStructure.CAN_ABOM = DISABLE;					// 事件触发通信 
	CAN_InitStructure.CAN_TTCM = DISABLE;					// 离线自动恢复

	CAN_Init(CAN1, &CAN_InitStructure);
	
	// CAN过滤器 CAN1 CAN2共用
	CAN_FilterInitTypeDef CAN_FilterInitStructure;
	CAN_FilterInitStructure.CAN_FilterNumber = 0;		// 指定初始化第几个过滤器
	
	// 配置需要过滤的ID 这里配置全通
	CAN_FilterInitStructure.CAN_FilterIdHigh = 0x0000;
	CAN_FilterInitStructure.CAN_FilterIdLow = 0x0000;
	CAN_FilterInitStructure.CAN_FilterMaskIdHigh = 0x0;
	CAN_FilterInitStructure.CAN_FilterMaskIdLow = 0x0;
	CAN_FilterInitStructure.CAN_FilterScale = CAN_FilterScale_32bit;		// 选择过滤器位宽
	CAN_FilterInitStructure.CAN_FilterMode = CAN_FilterMode_IdMask;			// 选择过滤器模式
	
	CAN_FilterInitStructure.CAN_FilterFIFOAssignment = CAN_Filter_FIFO0;	// 配置过滤器关联，即通过此过滤器的报文进FIFO1还是FIFO1
	CAN_FilterInitStructure.CAN_FilterActivation = ENABLE;		// 是否激活 相当于过滤器开关
	CAN_FilterInit(&CAN_FilterInitStructure);
}

uint8_t MyCAN_Transmit(uint32_t ID, uint8_t length, uint8_t* data)
{
	CanTxMsg TxMsg;
	TxMsg.StdId = ID;		// 标准ID
	TxMsg.ExtId = ID;		// 拓展ID
	TxMsg.IDE = CAN_ID_STD;		// 区分标准ID或拓展ID
	TxMsg.RTR = CAN_RTR_Data;		// 遥控标志位
	TxMsg.DLC = length;
	
	for(uint8_t i; i < length; i++)
	{
		TxMsg.Data[i] = data[i];
	}
	uint8_t box =  CAN_Transmit(CAN1, &TxMsg);
	
	// 检查发送状态
	uint32_t Timeout = 0;
	while( CAN_TransmitStatus(CAN1, box) != CAN_TxStatus_Ok )
	{
		Timeout ++;
		if(Timeout > 100000)
		{
			// 发送失败
			return 0u;
		}
	}
	// 发送成功
	return 1u;
}

uint8_t MyCAN_ReceiveFlag(void)
{
	if(CAN_MessagePending(CAN1, CAN_FIFO0) > 0)
	{
		return 1;
	}
	return 0;
}

void MyCAN_Receive(uint32_t* ID, uint8_t* DLC, uint8_t* data)
{
	CanRxMsg RxMsg;
	CAN_Receive(CAN1, CAN_FIFO0, &RxMsg);
	
	if (RxMsg.IDE == CAN_ID_STD)	// 标准格式
	{
		*ID = RxMsg.StdId;
	}
	else							// 拓展格式
	{
		*ID = RxMsg.ExtId;
	}
	
	if (RxMsg.RTR == CAN_RTR_DATA)	// 数据帧
	{
		*DLC = RxMsg.DLC;
		uint8_t i = 0;
		for(i = 0; i < *DLC; i++){
			data[i] = RxMsg.Data[i];
		}
	}
	else
	{
		// 遥控帧 暂不处理
	}

}
