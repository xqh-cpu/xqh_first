#ifndef __USART1_H_
#define __USART1_H_

#include "stm32f10x.h"

void Usart1_Config(void);
void Usart1_SendByte(uint16_t date);
void Usart1_SendBuff(uint8_t *buff,uint16_t length);
uint8_t Usart1_RecByte(void);

// XModem必需的带超时接收函数
int Usart1_RecByte_Timeout(uint32_t timeout_ms);
// 串口中断使能/失能控制函数
void Usart1_IT_RX_Cmd(FunctionalState NewState);
// 获取系统运行时间（毫秒）
uint32_t Usart1_GetTick(void);

#endif

