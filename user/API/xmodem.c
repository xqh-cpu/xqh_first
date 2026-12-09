#include "xmodem.h"
#include "usart1.h"
#include "SM4.h"
#include "stmflash.h"
#include <string.h>
#include <stdio.h>
#include "command.h"

// -------------------------- SM4配置 --------------------------
static const uint8_t sm4_key[16] = {
    0x01,0x23,0x45,0x67,0x89,0xAB,0xCD,0xEF,
    0xFE,0xDC,0xBA,0x98,0x76,0x54,0x32,0x10
};
static uint32_t sm4_rk[32];  // SM4轮密钥

// -------------------------- 模块私有变量 --------------------------
static uint8_t s_expected_packet_num = 1;      // 期望接收的包序号
static uint8_t s_transfer_in_progress = 0;     // 传输进行中标志
static uint16_t s_error_count = 0;             // 错误计数
static uint32_t s_current_flash_addr = 0;      // 当前Flash写入地址
static uint32_t s_flash_max_end_addr = 0;      // Flash最大可写地址

// -------------------------- 模块私有函数声明 --------------------------
static uint8_t Xmodem_ReceivePacket(uint8_t *packet_data);
static uint8_t Xmodem_ProcessPacketHeader(uint8_t header, uint8_t *data_length);
static uint8_t Xmodem_ValidateSequence(uint8_t packet_num, uint8_t packet_num_comp);
static int Xmodem_ReceiveData(uint8_t *data, uint16_t length);
static uint8_t Xmodem_WritePacketToFlash(uint8_t *packet_data, uint16_t data_length, uint8_t packet_num);

// -------------------------- 初始化 --------------------------
void Xmodem_Init(void)
{
    s_expected_packet_num = 1;
    s_transfer_in_progress = 0;
    s_error_count = 0;
    s_current_flash_addr = 0;
    s_flash_max_end_addr = 0;
    SM4_SetKey(sm4_rk, sm4_key); // 初始化SM4轮密钥
}

// -------------------------- 核心接收函数 --------------------------
Xmodem_Receive_Status Xmodem_ReceiveFirmware(uint32_t flash_start_addr, uint32_t max_write_size, uint32_t *received_size)
{
    uint8_t packet_data[XMODEM_SECTOR_SIZE] = {0};
    uint8_t retry_count = 0;
    uint8_t result = 0;

    Xmodem_Init();
    s_transfer_in_progress = 1;
    *received_size = 0;

    if (max_write_size == 0 || flash_start_addr < STM32_FLASH_BASE) return XMODEM_FLASH_FULL;

    s_current_flash_addr = flash_start_addr;
    s_flash_max_end_addr = flash_start_addr + max_write_size;

//    printf("\r\n[XModem] 启动固件接收...\r\n");
		Usart1_SendByte(PRINT_XMODEM_START);
//    printf("[XModem] 发送启动字符'%c'，请求CRC16模式\r\n", XMODEM_CRC_CHAR);
//		Usart1_SendByte(PRINT_XMODEM_SEND_CHAR);
    // 阶段1: 启动传输
    for (retry_count = 0; retry_count < XMODEM_MAX_RETRIES; retry_count++)
    {
        Usart1_SendByte(XMODEM_CRC_CHAR);
        result = Xmodem_ReceivePacket(packet_data);
        if (result == 0 || result == 1) break;
        for (volatile uint32_t i = 0; i < 100000; i++);
    }
    if (retry_count >= XMODEM_MAX_RETRIES) { s_transfer_in_progress = 0; return XMODEM_TIMEOUT; }

    // 阶段2: 循环接收数据包
    while (s_transfer_in_progress)
    {
        result = Xmodem_ReceivePacket(packet_data);
        switch (result)
        {
            case 0: // 成功接收
                s_error_count = 0;
                *received_size += XMODEM_SECTOR_SIZE;
                break;
            case 1: // 结束
                s_transfer_in_progress = 0;
                return XMODEM_SUCCESS;
            case 0xAA: // 取消
                s_transfer_in_progress = 0;
                return XMODEM_CANCELED;
            case 0xFF: // 错误
                s_error_count++;
                if (s_error_count > XMODEM_MAX_RETRIES)
                {
                    Usart1_SendByte(XMODEM_CAN);
                    s_transfer_in_progress = 0;
                    return XMODEM_CRC_ERROR;
                }
                break;
        }
    }
    return XMODEM_CANCELED;
}

// -------------------------- 接收单包 --------------------------
static uint8_t Xmodem_ReceivePacket(uint8_t *packet_data)
{
		/* 1. 接收包头 */
    int header = Usart1_RecByte_Timeout(XMODEM_TIMEOUT_MS);
    if (header == -1) return 0xFF;
		/* 2. 检查传输结束 */
    if (header == XMODEM_EOT) { Usart1_SendByte(XMODEM_ACK); return 1; }
		/* 3. 检查取消传输 */
    if (header == XMODEM_CAN) return 0xAA;

    uint8_t data_length = 0;
		/* 4. 处理包头，获取数据长度 */
    if (Xmodem_ProcessPacketHeader(header, &data_length) != 0) { Usart1_SendByte(XMODEM_NAK); return 0xFF; }
		/* 5. 接收包序号和反码 */
    uint8_t packet_num = Usart1_RecByte_Timeout(XMODEM_BYTE_TIMEOUT);
    uint8_t packet_num_comp = Usart1_RecByte_Timeout(XMODEM_BYTE_TIMEOUT);
    if (Xmodem_ValidateSequence(packet_num, packet_num_comp) != 0) { Usart1_SendByte(XMODEM_NAK); return 0xFF; }
		/* 6. 接收数据包内容 */
    if (Xmodem_ReceiveData(packet_data, data_length) != 0) { Usart1_SendByte(XMODEM_NAK); return 0xFF; }
		/* 7. 接收并校验CRC16 */
    uint16_t received_crc = (uint16_t)Usart1_RecByte_Timeout(XMODEM_BYTE_TIMEOUT) << 8;
    received_crc |= Usart1_RecByte_Timeout(XMODEM_BYTE_TIMEOUT);
    uint16_t calculated_crc = Xmodem_CalculateCRC16(packet_data, data_length);
    if (calculated_crc != received_crc) { Usart1_SendByte(calculated_crc);Usart1_SendByte(received_crc); Usart1_SendByte(XMODEM_NAK); return 0xFF; }
		/* 8. SM4解密 */
    // SM4解密
    for (int i = 0; i < XMODEM_SECTOR_SIZE; i += 16)
        SM4_DecryptBlock(packet_data + i, packet_data + i, sm4_rk);
		/* 9. 写入解密后的明文 */
    if (Xmodem_WritePacketToFlash(packet_data, data_length, packet_num) != 0) return 0xFF;
		/* 10. 发送ACK确认 */
    Usart1_SendByte(XMODEM_ACK);
    return 0;
}

// -------------------------- 包头与序号处理 --------------------------
static uint8_t Xmodem_ProcessPacketHeader(uint8_t header, uint8_t *data_length)
{
    if (header == XMODEM_SOH) { *data_length = XMODEM_SECTOR_SIZE; return 0; }
    return 0xFF;
}

static uint8_t Xmodem_ValidateSequence(uint8_t packet_num, uint8_t packet_num_comp)
{
    if ((uint8_t)(packet_num + packet_num_comp) != 0xFF) return 0xFF;
    if (packet_num < 1 || packet_num > 255) return 0xFF;
    return 0;
}

static int Xmodem_ReceiveData(uint8_t *data, uint16_t length)
{
    for (uint16_t i = 0; i < length; i++)
        if ((int)(data[i] = Usart1_RecByte_Timeout(XMODEM_BYTE_TIMEOUT)) == -1) return 0xFF;
    return 0;
}

// -------------------------- 写入Flash --------------------------
static uint8_t Xmodem_WritePacketToFlash(uint8_t *packet_data, uint16_t data_length, uint8_t packet_num)
{
    if (packet_num != s_expected_packet_num) { Usart1_SendByte(XMODEM_ACK); return 0xFF; }
    if ((s_current_flash_addr + data_length) > s_flash_max_end_addr) { Usart1_SendByte(XMODEM_CAN); return 0xFF; }

    STMFLASH_Write_NoCheck(s_current_flash_addr, (uint16_t*)packet_data, data_length / 2);
    s_current_flash_addr += data_length;

    s_expected_packet_num = (s_expected_packet_num >= 255) ? 1 : s_expected_packet_num + 1;
    return 0;
}

// -------------------------- CRC16计算 --------------------------
uint16_t Xmodem_CalculateCRC16(const uint8_t *data, uint16_t length)
{
    uint16_t crc = 0x0000;
    for (uint16_t i = 0; i < length; i++)
    {
        crc ^= (uint16_t)data[i] << 8;
        for (uint8_t j = 0; j < 8; j++)
            crc = (crc & 0x8000) ? (crc << 1) ^ 0x1021 : (crc << 1);
    }
    return crc;
}