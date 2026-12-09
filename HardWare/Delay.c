#include "stm32f10x.h"
#include "FreeRTOS.h"
#include "task.h"

/* 本工程自带的 core_cm3.h (CMSIS 1.30) 没有 DWT 定义, 这里直接按地址访问 */
#define DWT_CTRL_REG        (*(volatile uint32_t *)0xE0001000UL)
#define DWT_CYCCNT_REG      (*(volatile uint32_t *)0xE0001004UL)
#define DWT_CTRL_CYCCNTENA  (1UL << 0)
#define DEMCR_TRCENA        (1UL << 24)

/**
  * @brief  使能 DWT 周期计数器 (Cortex-M3 内核自带)
  *         注意: 不能再用 SysTick 做延时, SysTick 已归 FreeRTOS 内核所有
  */
static void DWT_Enable(void)
{
	if ((CoreDebug->DEMCR & DEMCR_TRCENA) == 0U)
	{
		CoreDebug->DEMCR |= DEMCR_TRCENA;
	}
	if ((DWT_CTRL_REG & DWT_CTRL_CYCCNTENA) == 0U)
	{
		DWT_CYCCNT_REG = 0U;
		DWT_CTRL_REG |= DWT_CTRL_CYCCNTENA;
	}
}

/**
  * @brief  微秒级延时 (忙等, 不阻塞调度器, 只用于 I2C 等短时序)
  * @param  xus 延时时长 (微秒)
  */
void Delay_us(uint32_t xus)
{
	uint32_t start;
	uint32_t cycles;

	if (xus == 0U) return;

	DWT_Enable();

	start  = DWT_CYCCNT_REG;
	cycles = xus * (SystemCoreClock / 1000000U);
	while ((DWT_CYCCNT_REG - start) < cycles)
	{
	}
}

/**
  * @brief  毫秒级延时
  *         调度器启动后调用 vTaskDelay (让出 CPU, 其他任务可运行);
  *         调度器启动前 (外设初始化阶段) 用 DWT 忙等。
  * @param  xms 延时时长 (毫秒)
  */
void Delay_ms(uint32_t xms)
{
	if (xTaskGetSchedulerState() != taskSCHEDULER_NOT_STARTED)
	{
		vTaskDelay(pdMS_TO_TICKS(xms));
	}
	else
	{
		while (xms--)
		{
			Delay_us(1000U);
		}
	}
}

/**
  * @brief  秒级延时
  * @param  xs 延时时长 (秒)
  */
void Delay_s(uint32_t xs)
{
	while (xs--)
	{
		Delay_ms(1000U);
	}
}
