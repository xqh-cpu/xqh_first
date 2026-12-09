#include "usart1.h"
#include "stdio.h"
#include "update.h"

// 系统运行时间计数（毫秒）
volatile uint32_t g_system_tick = 0;

// 升级命令接收全局变量（仅用于接收升级触发指令）
uint8_t g_upgrade_cmd = 0;

// ==============================================
// USART1中断服务函数
// 仅接收升级命令，不直接写Flash
// ==============================================
void USART1_IRQHandler(void)
{
    GPIO_ResetBits(GPIOB, GPIO_Pin_6);
    for(uint16_t i = 0; i < 100; i++); // 等待电平稳定

    if(USART_GetITStatus(USART1, USART_IT_RXNE) == SET)
    {
        uint8_t rx_byte = USART_ReceiveData(USART1);
        IAP_Cmd_Receive_Byte(rx_byte);  // 传给指令检测模块
        USART_ClearITPendingBit(USART1, USART_IT_RXNE);
    }

    GPIO_SetBits(GPIOB, GPIO_Pin_6);
}

// ==============================================
// 重写printf函数
// ==============================================
int fputc(int ch, FILE *f)
{
    Usart1_SendByte(ch);
    return ch;
}

// ==============================================
// USART1初始化函数
// ==============================================
void Usart1_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStruct;
    USART_InitTypeDef USART_InitStruct;
    NVIC_InitTypeDef NVIC_InitStruct;

    // 1. 开时钟：GPIOA, GPIOB, USART1, AFIO
    RCC_APB2PeriphClockCmd(
        RCC_APB2Periph_GPIOA |
        RCC_APB2Periph_GPIOB |
        RCC_APB2Periph_USART1 |
        RCC_APB2Periph_AFIO,
        ENABLE
    );

    // 2. 开启 USART1 重映射 → TX=PB6 RX=PB7
    GPIO_PinRemapConfig(GPIO_Remap_USART1, ENABLE);

    // 3. 配置 PB6 (TX) 复用推挽输出
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_6;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &GPIO_InitStruct);

    // 4. 配置 PB7 (RX) 上拉输入
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_7;
    GPIO_Init(GPIOB, &GPIO_InitStruct);

    // 5. 串口参数
    USART_InitStruct.USART_BaudRate = 9600;
    USART_InitStruct.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStruct.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
    USART_InitStruct.USART_Parity = USART_Parity_Even;
    USART_InitStruct.USART_StopBits = USART_StopBits_1;
    USART_InitStruct.USART_WordLength = USART_WordLength_9b;
    USART_Init(USART1, &USART_InitStruct);

    // 6. 中断配置
    NVIC_InitStruct.NVIC_IRQChannel = USART1_IRQn;
    NVIC_InitStruct.NVIC_IRQChannelCmd = ENABLE;
    NVIC_InitStruct.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStruct.NVIC_IRQChannelSubPriority = 1;
    NVIC_Init(&NVIC_InitStruct);

    // 7. 打开接收中断
    USART_ITConfig(USART1, USART_IT_RXNE, ENABLE);

    // 8. RS485上电默认进入接收模式
    GPIO_ResetBits(GPIOB, GPIO_Pin_6);

    // 9. 使能串口
    USART_Cmd(USART1, ENABLE);

    // 初始化指令检测模块
    IAP_Cmd_Check_Init();
}

// ==============================================
// 发送一个字节
// ==============================================
void Usart1_SendByte(uint16_t data)
{
    GPIO_SetBits(GPIOB, GPIO_Pin_6);  // RS485发送模式
    for(uint16_t i = 0; i < 100; i++); // 等待电平稳定

    while(USART_GetFlagStatus(USART1, USART_FLAG_TC) == RESET);
    USART_SendData(USART1, data);

    GPIO_ResetBits(GPIOB, GPIO_Pin_6); // 回到接收模式
}

// ==============================================
// 串口发送缓冲区数据
// ==============================================
void Usart1_SendBuff(uint8_t *buff, uint16_t length)
{
    for(uint16_t i = 0; i < length; i++)
    {
        Usart1_SendByte(buff[i]);
    }
}

// ==============================================
// 串口阻塞接收数据
// ==============================================
uint8_t Usart1_RecByte(void)
{
    while(USART_GetFlagStatus(USART1, USART_FLAG_RXNE) == RESET);
    return USART_ReceiveData(USART1);
}

// ==============================================
// 带超时的串口接收（XModem依赖）
// 返回值：0xFF=超时，其他=收到的字节
// ==============================================
int Usart1_RecByte_Timeout(uint32_t timeout_ms)
{
    uint32_t start = g_system_tick;

    while(1)
    {
        if(USART_GetFlagStatus(USART1, USART_FLAG_RXNE) != RESET)
        {
            return (uint8_t)USART_ReceiveData(USART1);
        }

        if(g_system_tick - start > timeout_ms)
        {
            return -1;  // 超时
        }
    }
}

// ==============================================
// 串口接收中断使能/失能
// ==============================================
void Usart1_IT_RX_Cmd(FunctionalState NewState)
{
    USART_ITConfig(USART1, USART_IT_RXNE, NewState);
}

// ==============================================
// 获取系统运行时间（毫秒）
// ==============================================
uint32_t Usart1_GetTick(void)
{
    return g_system_tick;
}