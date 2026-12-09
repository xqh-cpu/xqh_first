#include "time2.h"

/**
  * @brief  TIM2 定时器初始化
  *         定时器频率计算：
  *         TIM2计数频率 = 72MHz / (Prescaler + 1) = 1MHz
  *         定时周期 = (Period + 1) / 1MHz = 1ms
  */
void Tim2_Config(void)
{
    // 1. 开启 TIM2 时钟
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);

    // 2. 定时器基本配置
    TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStruct;
    TIM_TimeBaseInitStruct.TIM_ClockDivision = TIM_CKD_DIV1;       // 不分频
    TIM_TimeBaseInitStruct.TIM_CounterMode = TIM_CounterMode_Up;   // 向上计数
    TIM_TimeBaseInitStruct.TIM_Period = 1000 - 1;                  // 自动重装载值
    TIM_TimeBaseInitStruct.TIM_Prescaler = 72 - 1;                 // 预分频器
    TIM_TimeBaseInit(TIM2, &TIM_TimeBaseInitStruct);

    // 3. 配置 NVIC 中断
    NVIC_InitTypeDef NVIC_InitStruct;
    NVIC_InitStruct.NVIC_IRQChannel = TIM2_IRQn;
    NVIC_InitStruct.NVIC_IRQChannelCmd = ENABLE;
    NVIC_InitStruct.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStruct.NVIC_IRQChannelSubPriority = 1;
    NVIC_Init(&NVIC_InitStruct);

    // 4. 使能 TIM2 更新中断
    TIM_ITConfig(TIM2, TIM_IT_Update, ENABLE);

    // 5. 启动定时器
    TIM_Cmd(TIM2, ENABLE);
}

/**
  * @brief  TIM2 中断服务函数
  *         每 1ms 进入一次中断，可在此执行定时操作
  */
void TIM2_IRQHandler(void)
{
    if (TIM_GetITStatus(TIM2, TIM_IT_Update) == SET)
    {
        // TODO: 1ms 定时操作
        // 例如：增加全局系统时钟计数
        // g_system_tick++;  

        // 清除中断标志
        TIM_ClearITPendingBit(TIM2, TIM_IT_Update);
    }
}