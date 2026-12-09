#ifndef __XMODEM_H
#define __XMODEM_H
#include "stm32f10x.h"

/* XModem协议核心配置 */
#define XMODEM_MAX_RETRIES    10      /* 最大重试次数 */
#define XMODEM_TIMEOUT_MS     3000    /* 启动传输超时时间 */
#define XMODEM_BYTE_TIMEOUT   1000    /* 单字节接收超时时间 */
#define XMODEM_SECTOR_SIZE    128     /* 标准XModem数据包大小 */

/* XModem协议控制字符 */
#define XMODEM_SOH            0x01    /* 数据包开始 */
#define XMODEM_EOT            0x04    /* 传输结束 */
#define XMODEM_ACK            0x06    /* 确认 */
#define XMODEM_NAK            0x15    /* 否认 */
#define XMODEM_CAN            0x18    /* 取消传输 */
#define XMODEM_CRC_CHAR       'C'     /* CRC16模式启动字符 */

/* 接收状态枚举 */
typedef enum {
    XMODEM_SUCCESS = 0,
    XMODEM_TIMEOUT,
    XMODEM_CANCELED,
    XMODEM_FLASH_FULL,
    XMODEM_CRC_ERROR,
    XMODEM_SEQUENCE_ERROR,
    XMODEM_INVALID_HEADER
} Xmodem_Receive_Status;

/* 函数声明 */
void Xmodem_Init(void);
// 核心函数：接收固件直接写入指定Flash地址，返回接收状态和实际接收大小
Xmodem_Receive_Status Xmodem_ReceiveFirmware(uint32_t flash_start_addr, uint32_t max_write_size, uint32_t *received_size);
uint16_t Xmodem_CalculateCRC16(const uint8_t *data, uint16_t length);

#endif