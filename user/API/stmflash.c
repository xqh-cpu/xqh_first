#include "stmflash.h"
#include "delay.h"
#include "usart1.h"

/**
  * @brief  读取指定地址的半字（16位数据）
  * @param  faddr 读地址（必须为2的倍数）
  * @retval 读取的数据
  */
u16 STMFLASH_ReadHalfWord(u32 faddr)
{
    return *(vu16*)faddr; 
}

/**
  * @brief  从指定地址开始读出指定长度的数据
  * @param  ReadAddr 起始地址
  * @param  pBuffer 数据指针
  * @param  NumToRead 半字数量
  */
void STMFLASH_Read(u32 ReadAddr, u16 *pBuffer, u16 NumToRead)
{
    for(u16 i = 0; i < NumToRead; i++)
    {
        pBuffer[i] = STMFLASH_ReadHalfWord(ReadAddr);
        ReadAddr += 2; // 每次偏移2字节
    }
}

/**
  * @brief  不检查的写入
  * @param  WriteAddr 起始写入地址
  * @param  pBuffer 数据指针
  * @param  NumToWrite 半字数量
  */
void STMFLASH_Write_NoCheck(u32 WriteAddr, u16 *pBuffer, u16 NumToWrite)
{
    FLASH_Unlock(); // 解锁
    for(u16 i = 0; i < NumToWrite; i++)
    {
        FLASH_ProgramHalfWord(WriteAddr, pBuffer[i]);
        WriteAddr += 2;
    }
    FLASH_Lock();   // 上锁
}

/**
  * @brief  擦除Flash页
  * @param  startAddr 起始地址（必须为页起始地址，1k整数倍）
  * @param  eraseSize 擦除大小（必须为1k整数倍）
  * @retval 0:成功, 1:非法地址, 2:起始地址非页首
  */
uint8_t STMFLASH_Erase(u32 startAddr, u32 eraseSize)
{
    if(startAddr < STM32_FLASH_BASE || startAddr >= (STM32_FLASH_BASE + 1024 * STM32_FLASH_SIZE))
        return 1; // 非法地址
    if(startAddr % STM_SECTOR_SIZE != 0)
        return 2; // 起始地址非页首

    uint16_t len = eraseSize / STM_SECTOR_SIZE;
    if(eraseSize % STM_SECTOR_SIZE)
        len++;

    FLASH_Unlock();
    for(uint16_t i = 0; i < len; i++)
    {
        FLASH_ErasePage(startAddr + i * STM_SECTOR_SIZE);
    }
    FLASH_Lock();
    return 0;
}

/**
  * @brief  写入一个半字（16位）
  * @param  startAddr 写入地址
  * @param  data 数据
  */
void STMFLASH_WriteHalfWord(u32 startAddr, u16 data)
{
    FLASH_Unlock();
    FLASH_ProgramHalfWord(startAddr, data);
    FLASH_Lock();
}