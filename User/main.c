#include "stm32f10x.h"                  // Device header
#include "FreeRTOS.h"
#include "task.h"
#include "Delay.h"
#include "OLED.h"
//#include "BlueTooth.h"   // 蓝牙已停用, USART3 改接 WiFi(ESP32)
#include "Servo.h"
#include "PetAction.h"
#include "Face_Config.h"
#include "PWM.h"
#include "PowerDetection.h"
#include "Variable.h"
#include "Led_Breathing.h"
#include "Timer.h"
#include "Voice.h"
#include "WiFi.h"


/* Voice.c 中实现, 等待语音串口命令队列 */
void Voice_Task(void *argument);

/* FreeRTOS 栈溢出钩子 (configCHECK_FOR_STACK_OVERFLOW = 2) */
void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
	(void)xTask;
	(void)pcTaskName;
	taskDISABLE_INTERRUPTS();
	for (;;)
	{
	}
}

/* ---------------- 显示任务 ----------------
 * 表情刷新 + AI 模式超时退出。
 * OLED 是软件 I2C, 一帧要一百多毫秒, 实际刷新率受此限制;
 * 这里用 20ms 周期做节拍, 忙不过来时 vTaskDelayUntil 会自动顺延。
 */
static void Task_Display(void *argument)
{
	TickType_t last = xTaskGetTickCount();
	(void)argument;

	for (;;)
	{
		/* AI 模式超时退出 (AI_Timeout 由 TIM3 中断每 20ms 递减) */
		if (AI_Mode && AI_Timeout == 0)
		{
			AI_Mode = 0;
			AI_ResponseReady = 0;
			Face_Mode = 5;
			Action_Mode = 2;
		}

		/* 显示表情(含电量) */
		Face_Config();

		vTaskDelayUntil(&last, pdMS_TO_TICKS(20));
	}
}

/* ---------------- 动作任务 ----------------
 * 舵机动作都是"阻塞式顺序执行"的 (内部 Delay_ms 已改为 vTaskDelay),
 * 放在独立任务里就不会拖住显示和 WiFi。
 */
static void Task_Action(void *argument)
{
	(void)argument;

	for (;;)
	{
		PetAction_Perform();

		/* 空闲(如直立/摇尾关闭)时避免空转 */
		vTaskDelay(pdMS_TO_TICKS(10));
	}
}

/* ---------------- WiFi 任务 ----------------
 * 解析 USART3 收到的 ESP32 数据。
 */
static void Task_WiFi(void *argument)
{
	(void)argument;

	for (;;)
	{
		WiFi_Process();
		vTaskDelay(pdMS_TO_TICKS(10));
	}
}

int main(void)
{
	GetBattery_Init();//电量检测初始化
	Servo_Init();//舵机初始化
	OLED_Init();//OLED初始化
	Timer_Init();//定时器初始化
	//BlueTooth_Init();//蓝牙初始化 (已停用, USART3 改接 WiFi)
	Voice_Init();//语音初始化 (同时创建语音命令队列)
	WiFi_Init();//WiFi串口初始化 (USART3, H11接口接ESP32)

	OLED_ShowImage(0,0,128,64,Face_eyes);
	OLED_Update();

	xTaskCreate(Task_Display, "disp",  384, NULL, 2, NULL);
	xTaskCreate(Task_Action,  "act",   256, NULL, 2, NULL);
	xTaskCreate(Task_WiFi,    "wifi",  384, NULL, 3, NULL);
	xTaskCreate(Voice_Task,   "voice", 256, NULL, 4, NULL);

	vTaskStartScheduler();	/* 正常情况下不会返回 */

	/* 堆空间不足导致调度器启动失败时才走到这里 */
	while (1)
	{
	}
}

/*每20ms进一次中断*/
void TIM3_IRQHandler(void)
{
	if(TIM_GetITStatus(TIM3,TIM_IT_Update)==SET)
	{
		/*电量检测*/
		GetCur_Power();
		/*呼吸灯*/
		LED_Breathing();

		/*AI超时倒计时 (20ms/tick, 500=10秒)*/
		if(AI_Timeout > 0) AI_Timeout--;

		TIM_ClearITPendingBit(TIM3,TIM_IT_Update);
	}
}
