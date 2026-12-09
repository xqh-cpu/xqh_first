#include "delay.h"

/**
  * @brief  微秒级延时
  * @param  xus 延时时长（微秒）
  * @retval 无
  * @note   支持最大延时约 233015 us，超大延时会分块处理
  */
void Delay_us(uint32_t xus)
{
    while(xus)
    {
        // 每次分块，防止 SysTick 超载
        uint32_t chunk = (xus > 200000) ? 200000 : xus;

        SysTick->LOAD = 64 * chunk;  // 系统时钟 64 MHz
        SysTick->VAL = 0;             // 清零当前计数
        SysTick->CTRL = 0x05;         // 启动定时器，时钟源 HCLK

        while (!(SysTick->CTRL & 0x10000)); // 等待计数完成

        SysTick->CTRL = 0x04;         // 关闭定时器
        xus -= chunk;
    }
}

/**
  * @brief  毫秒级延时
  * @param  xms 延时时长（毫秒）
  * @retval 无
  */
void Delay_ms(uint32_t xms)
{
    while(xms--)
    {
        Delay_us(1000);
    }
}

/**
  * @brief  秒级延时
  * @param  xs 延时时长（秒）
  * @retval 无
  */
void Delay_s(uint32_t xs)
{
    while(xs--)
    {
        Delay_ms(1000);
    }
}