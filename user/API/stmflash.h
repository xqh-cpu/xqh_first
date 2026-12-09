#ifndef __STMFLASH_H__
#define __STMFLASH_H__

#include "stm32f10x.h"  

#define STM32_FLASH_SIZE 64 	 		//所选STM32的FLASH容量大小(单位为K)

#if STM32_FLASH_SIZE<256
#define STM_SECTOR_SIZE 1024 //字节
#else 
#define STM_SECTOR_SIZE	2048
#endif	


//FLASH起始地址
#define STM32_FLASH_BASE 0x08000000 	//STM32 FLASH的起始地址
//FLASH解锁键值
 
u16 STMFLASH_ReadHalfWord(u32 faddr);
void STMFLASH_Write_NoCheck(u32 WriteAddr, u16 *pBuffer, u16 NumToWrite);
void STMFLASH_Read(u32 ReadAddr, u16 *pBuffer, u16 NumToRead);
uint8_t STMFLASH_Erase(u32 startAddr, u32 eraseSize);
void STMFLASH_WriteHalfWord(u32 startAddr, u16 data);

#endif

















