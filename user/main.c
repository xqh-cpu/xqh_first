#include "stm32f10x.h"
#include "delay.h"
#include "time2.h"
#include "usart1.h"
#include "stdio.h"
#include "stmflash.h"
#include "update.h"
#include "command.h"

// 全局变量
uint16_t Time_Period[2] = {0, 3000};
volatile uint32_t sys_tick;
extern uint8_t s_iap_upgrade_flag;
extern uint8_t s_iap_version_flag;

// 函数声明
void Delay(void);

void SystemClock_HSI_PLL_64MHz(void) {
    // 1. 使能 HSI
    RCC->CR |= RCC_CR_HSION;
    while ((RCC->CR & RCC_CR_HSIRDY) == 0);

    // 2. 配置 Flash 等待周期（64MHz 需要 2 个等待周期）
    FLASH->ACR = FLASH_ACR_PRFTBE | FLASH_ACR_LATENCY_2;

    // 3. 配置 AHB/APB 分频
    RCC->CFGR &= ~(RCC_CFGR_HPRE | RCC_CFGR_PPRE1 | RCC_CFGR_PPRE2);
    RCC->CFGR |= RCC_CFGR_HPRE_DIV1    // HCLK = SYSCLK
               | RCC_CFGR_PPRE2_DIV1   // PCLK2 = HCLK
               | RCC_CFGR_PPRE1_DIV2;  // PCLK1 = HCLK/2（最大 36MHz）

    // 4. 配置 PLL：HSI/2 * 16 = 64MHz
    RCC->CFGR &= ~(RCC_CFGR_PLLSRC | RCC_CFGR_PLLXTPRE | RCC_CFGR_PLLMULL);
    RCC->CFGR |= RCC_CFGR_PLLSRC_HSI_Div2  // HSI/2 = 4MHz
               | RCC_CFGR_PLLMULL16;       // 16 倍频 = 64MHz

    // 5. 使能 PLL
    RCC->CR |= RCC_CR_PLLON;
    while ((RCC->CR & RCC_CR_PLLRDY) == 0);

    // 6. 切换系统时钟到 PLL
    RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_SW) | RCC_CFGR_SW_PLL;
    while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL);

    // 7. 更新系统时钟变量
    SystemCoreClock = 64000000;  // 64MHz
}

int main(void) {
    SystemClock_HSI_PLL_64MHz();
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
    SysTick_Config(SystemCoreClock / 1000);
    Usart1_Config();

//    // 打印系统信息
//    printf("\r\n====================================\r\n");
//    printf("当前运行分区: APP1 (0x%08X)\r\n", FLASH_APP1_ADDR);
//    printf("升级备份分区: APP2 (0x%08X)\r\n", FLASH_APP2_ADDR);
//    printf("请发送十六进制指令: AA 55 01 FF 进入升级模式\r\n");
//    printf("====================================\r\n");
//    printf("3 秒时间确认是否需要更新程序：\r\n");

		Usart1_SendByte(PRINT_SEND_CMD);// 请发送十六进制指令: AA 55 01 FF 进入升级模式，3 秒时间确认是否需要更新程序
//    Check_UPdate_Flag();  // 检查是否有程序需要更新
		Time_Period[0]=0;
    while (1) {
			if(Time_Period[0]>=Time_Period[1])
        {
//            Time_Period[0]=0;
            // 核心：检测升级指令是否匹配
						Check_UPdate_Flag();  // 检查是否有程序需要更新
						Usart1_SendByte(PRINT_SEND_CMD);// 请发送十六进制指令: AA 55 01 FF 进入升级模式，3 秒时间确认是否需要更新程序
//						printf("3 秒时间发送升级指令：\r\n");
//						if (IAP_Cmd_Is_Matched()) {}
//						if (Version_Cmd_Is_Matched()) {}
						Time_Period[0]=0;
        }
    }
}

void Delay(void) {
    uint32_t i = 4000000;
    while (i--) {
        // 空循环延时
    }
}