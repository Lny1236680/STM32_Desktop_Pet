#include "stm32f10x.h"                  // Device header
#include "PWM.h"
#include "PetAction.h"
#include "Face_Config.h"
#include "Variable.h"

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

/* 语音串口命令队列: ISR 投递, Voice_Task 取走处理 */
QueueHandle_t VoiceQueue = NULL;

void Voice_Init(void)
{
	VoiceQueue = xQueueCreate(8, sizeof(uint8_t));

	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA,ENABLE);//开启GPIOA时钟
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1,ENABLE);//开启串口时钟
	//语音
	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode=GPIO_Mode_AF_PP;//复用推挽输出模式
	GPIO_InitStructure.GPIO_Pin=GPIO_Pin_9;//默认PA9是USART1_TX的复用
	GPIO_InitStructure.GPIO_Speed=GPIO_Speed_50MHz;
	GPIO_Init(GPIOA,&GPIO_InitStructure);
	GPIO_InitStructure.GPIO_Mode=GPIO_Mode_IPU;//复用上拉输入模式
	GPIO_InitStructure.GPIO_Pin=GPIO_Pin_10;//默认PA9是USART1_RX的复用
	GPIO_InitStructure.GPIO_Speed=GPIO_Speed_50MHz;
	GPIO_Init(GPIOA,&GPIO_InitStructure);
	
	USART_InitTypeDef UASRT_InitStructure;//USART初始化
	UASRT_InitStructure.USART_BaudRate=9600;//波特率9600
	UASRT_InitStructure.USART_HardwareFlowControl=USART_HardwareFlowControl_None;//不需要硬件流控制
	UASRT_InitStructure.USART_Mode=USART_Mode_Rx|USART_Mode_Tx;//接受与发送均打开
	UASRT_InitStructure.USART_Parity=USART_Parity_No;//不需要奇偶校验
	UASRT_InitStructure.USART_StopBits=USART_StopBits_1;//停止位为1
	UASRT_InitStructure.USART_WordLength=USART_WordLength_8b;//字长8位
	USART_Init(USART1,&UASRT_InitStructure);
	
	USART_ITConfig(USART1,USART_IT_RXNE,ENABLE);//语音接收中断配置，也就是如果接送到消息就直接中断

	//中断
	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4);//分组4
	//语音中断配置
	NVIC_InitTypeDef NVIC_InitStructure;
	NVIC_InitStructure.NVIC_IRQChannel=USART1_IRQn;//特定的通道
	NVIC_InitStructure.NVIC_IRQChannelCmd=ENABLE;//通道使能
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority=6;//抢占式优先级为6
	NVIC_InitStructure.NVIC_IRQChannelSubPriority=1;//响应优先级为1
	NVIC_Init(&NVIC_InitStructure);
	
	USART_Cmd(USART1,ENABLE);//USART1使能打开
}

void USART1_IRQHandler(void)
{
	if(USART_GetITStatus(USART1,USART_IT_RXNE)==SET)//如果接受到
	{	
		
		{ uint8_t ch = (uint8_t)USART_ReceiveData(USART1); BaseType_t woken = pdFALSE; if (VoiceQueue != NULL) xQueueSendFromISR(VoiceQueue, &ch, &woken); portYIELD_FROM_ISR(woken); }
		
		
		USART_ClearITPendingBit(USART1,USART_IT_RXNE);
	}
}

/* 语音命令任务: 从队列取字节并交给动作判断 */
/* action command bytes: a new one aborts any running action */
static uint8_t IsActionCmd(uint8_t c)
{
	switch (c)
	{
		case 0x29: case 0x30: case 0x31: case 0x32: case 0x33:
		case 0x34: case 0x35: case 0x36: case 0x37:
		case 0x41: case 0x42: case 0x48: case 0x49:
			return 1;
		default:
			return 0;
	}
}

void Voice_Task(void *argument)
{
	uint8_t ch;
	(void)argument;

	for (;;)
	{
		if (xQueueReceive(VoiceQueue, &ch, portMAX_DELAY) == pdPASS)
		{
			if (IsActionCmd(ch)) Action_CmdSeq++;
			RxData_Voice = ch;
			PetAction_Judgmengt(0);
		}
	}
}
