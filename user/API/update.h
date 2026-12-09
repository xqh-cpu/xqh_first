#ifndef __UPDATE_H_
#define __UPDATE_H_

#include "stm32f10x.h"
#include "xmodem.h"

//我们使用的FLASH大小：64K
//0x08000000-0x0800FFFF
//Boot -- 14K		0x08000000-0x080037FF		0x3800
//APP1 -- 24K		0x08003800-0x080097FF		0x6000
//APP2 -- 24K		0x08009800-0x0800F7FF		0x6000   
#define BOOT_SIZE					0x3800
#define FLASH_APP1_ADDR		0x08003800  		//第一个应用程序APP1起始地址(存放在FLASH)
#define FLASH_APP2_ADDR		0x08009800      //第二个应用程序APP2的起始地址
#define APP1_FLAG_ADDR		(FLASH_APP2_ADDR-4)	//APP1是否有更新程序标志位
#define APP2_FLAG_ADDR		(0x0800F800-4)	//APP2是否有更新程序标志位   
#define APP_SIZE					(0x6000/STM_SECTOR_SIZE)	//分给APP的页数量
#define APP_MAX_SIZE			0x6000   //24K
#define APP2_FLAG_VALID		0xAAAA  // 有效升级标志

// ===================== 版本号存放地址 =====================
#define APP_VERSION_PAGE_ADDR	0x0800FC00  //页首地址
#define APP_VERSION_ADDR      (0x08010000 - 16)   // Flash最后16字节，放版本字符串
#define APP_VERSION_STR_MAX   16                 // 版本字符串最长16字节

// 特定十六进制升级指令定义（4字节序列，可自定义）
#define IAP_CMD_LEN    				 4
#define IAP_UPGRADE_CMD        {0xAA, 0x55, 0x01, 0xFF}	// 进入升级模式指令
#define IAP_VERSION_CMD        {0xAA, 0xBB, 0x02, 0xEE}	// 查询版本号指令

typedef  void (*pFunction)(void);   //函数指针  函数指针是一个指针，指向1个函数
//char *pFunction(void); //指针函数   指针函数是一个函数，返回的是1个指针(地址)

void Check_UPdate_Flag(void);
void UpdateFun(void);
void UserFlashAppRun(void);
void IAP_Load_App(u32 AppxAddr);
void Erase_APP1(void);
void Erase_APP2(void);

extern uint8_t RecvBuff[2];
extern uint32_t RecvNum;
extern uint32_t Addr;
extern uint8_t RecvTime;

void NVIC_SETVectorTable(void);
// XModem固件升级入口函数和版本号查看入口函数
uint8_t IAP_Upgrade_Firmware(void);
uint8_t Version_Cmd_Is_Matched(void);
// 指令检测相关函数
void IAP_Cmd_Check_Init(void);
void IAP_Cmd_Receive_Byte(uint8_t byte);
uint8_t IAP_Cmd_Is_Matched(void);
void IAP_Cmd_Timeout_Handler(void);
int IAP_Timeout(void);

void APP_SetVersion(const char *version);
void APP_GetVersion(char *version);
void APP_SendVersion(void);

#endif

