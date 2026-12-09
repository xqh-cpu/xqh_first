#include "update.h"
#include "stmflash.h"
#include "stdio.h"
#include "usart1.h"
#include "string.h"
#include "delay.h"
#include "command.h"

// 外部变量
extern uint8_t s_iap_upgrade_flag;
extern volatile uint32_t sys_tick;

// 常量
const u16 App2_Valid_Flag[2] = {APP2_FLAG_VALID, APP2_FLAG_VALID};

// 升级接收缓冲
uint8_t RecvBuff[2] = {0};    // 存放准备写入APP2的数据
uint32_t RecvNum = 0;         // 已接收数据大小
uint32_t Addr = FLASH_APP2_ADDR;  // 当前写入APP2地址
uint8_t RecvTime = 0;         // 判断是否接收完成
uint8_t RecvOver = 0;         // 接收完成标志

// IAP指令检测模块私有变量
static uint8_t s_iap_cmd_buf[IAP_CMD_LEN] = {0}; 
static uint32_t s_iap_cmd_last_tick = 0;
static uint8_t s_iap_rx_count = 0;  

uint8_t s_iap_upgrade_flag = 0;   // 升级触发标志
uint8_t s_iap_version_flag = 0;   // 查看版本号触发标志

const uint8_t upgrade_cmd[IAP_CMD_LEN] = IAP_UPGRADE_CMD;
const uint8_t version_cmd[IAP_CMD_LEN] = IAP_VERSION_CMD;

// ==============================================
// BootLoader功能：延时检查是否有更新标志
// 1. 有更新标志 -> 将APP2搬运到APP1并执行
// 2. 没有更新标志 -> 执行APP1
// 3. APP1和APP2都无程序 -> 停留在BootLoader
// ==============================================
void Check_UPdate_Flag(void)
{
    int iap_count = IAP_Timeout();
    uint16_t App1FlagBuff[2] = {0};
    uint16_t App2FlagBuff[2] = {0};

    STMFLASH_Read(APP1_FLAG_ADDR, App1FlagBuff, 2);
    STMFLASH_Read(APP2_FLAG_ADDR, App2FlagBuff, 2);

    if(iap_count == 0 && App2FlagBuff[0] == 0xAAAA && App2FlagBuff[1] == 0xAAAA) 
    {
        // APP2区域有更新程序
//        printf("有程序需要更新,开始更新\r\n");
				Usart1_SendByte(PRINT_UPDATE_NEED);
        if(IAP_Upgrade_Firmware() == 0)
				{
            // 更新成功，将APP2搬运到APP1
            UpdateFun();
				}
        else
				{
//						printf("程序更新出错！！！\r\n");
						Usart1_SendByte(PRINT_UPDATE_ERROR);
						// 检查是否有原程序（APP1）
						if (App1FlagBuff[0] == 0xAAAA && App1FlagBuff[1] == 0xAAAA)
						{
//								printf("执行原有程序回退\r\n");
								Usart1_SendByte(PRINT_ROLLBACK);
								__disable_irq();
								UserFlashAppRun(); // 执行APP1
						}
						else
						{
								UserFlashAppRun();
//								printf("没有可回退的原程序，系统停止！！！\r\n");
								Usart1_SendByte(PRINT_ROLLBACK_NONE);
						}					
				}
    }
    else 
    {
        if(App1FlagBuff[0] == 0xAAAA && App1FlagBuff[1] == 0xAAAA)
        {
//            printf("没有新的程序,执行原有程序\r\n");
						Usart1_SendByte(PRINT_NO_UPDATE);
            __disable_irq();
            UserFlashAppRun(); // 执行APP1
        }
        else
        {
						UserFlashAppRun();
//            printf("没有可回退的原程序，系统停止！！！\r\n");
						Usart1_SendByte(PRINT_ROLLBACK_NONE);
        }
    }   
}

// ==============================================
// 擦除APP1和APP2区域
// ==============================================
void Erase_APP1(void)
{
    uint8_t res = STMFLASH_Erase(FLASH_APP1_ADDR, APP_MAX_SIZE);
//    printf(res == 0 ? "[IAP] APP1备份区域擦除成功\r\n" 
//                    : "[IAP] APP1区域擦除失败，错误码：%d\r\n", res);
}

void Erase_APP2(void)
{
    uint8_t res = STMFLASH_Erase(FLASH_APP2_ADDR, APP_MAX_SIZE);
//    printf(res == 0 ? "[IAP] APP2备份区域擦除成功\r\n" 
//                    : "[IAP] APP2区域擦除失败，错误码：%d\r\n", res);
}

// ==============================================
// 将APP2区域代码搬运到APP1区域，每次搬运2K
// ==============================================
uint16_t ReadBuff[STM_SECTOR_SIZE/2] = {0};

void UpdateFun(void)
{
//    printf("开始更新固件...\r\n");
		Usart1_SendByte(PRINT_START_FW_UPDATE);
    Erase_APP1();

    for(uint16_t i = 0; i < APP_SIZE; i++)
    {
//        printf("正在更新固件 %d...\r\n", i);
				Usart1_SendByte(PRINT_FW_UPDATE_PROGRESS);
//				Usart1_SendByte((i >> 8) & 0xFF);
//				Usart1_SendByte(i & 0xFF);
        STMFLASH_Read(FLASH_APP2_ADDR + i * STM_SECTOR_SIZE, ReadBuff, STM_SECTOR_SIZE/2);
        STMFLASH_Write_NoCheck(FLASH_APP1_ADDR + i * STM_SECTOR_SIZE, ReadBuff, STM_SECTOR_SIZE/2);
    }

//    printf("固件更新完成!\r\n");
		Usart1_SendByte(PRINT_FW_UPDATE_OK);
    STMFLASH_Write_NoCheck(APP1_FLAG_ADDR, (u16*)App2_Valid_Flag, 2); // 设置APP1标志
    Erase_APP2();
    __disable_irq();
    UserFlashAppRun(); // 跳转执行APP1
}

// ==============================================
// 跳转到用户APP执行
// ==============================================
void UserFlashAppRun(void)
{
//    printf("开始执行FLASH用户代码!!\r\n");
		Usart1_SendByte(PRINT_JUMP_USER_APP);
    if(((*(vu32*)(FLASH_APP1_ADDR + 4)) & 0xFF000000) == 0x08000000)
    {
//        printf("成功跳转APP1区域执行\r\n");
				Usart1_SendByte(PRINT_JUMP_APP1_OK);
        IAP_Load_App(FLASH_APP1_ADDR);
    }
    else
    {
//        printf("APP程序加载失败!\r\n");
				Usart1_SendByte(PRINT_LOAD_APP_FAILED);
    }                                    
}

pFunction Jump_To_Application;

void IAP_Load_App(u32 AppxAddr)
{
    if(((*(__IO uint32_t*)AppxAddr) & 0x2FFE0000) == 0x20000000)
    { 
        Jump_To_Application = (pFunction)*(uint32_t*)(AppxAddr + 4);
        __set_MSP(*(__IO uint32_t*)AppxAddr);
        Jump_To_Application();
    }   
}

// ==============================================
// IAP指令检测模块
// ==============================================
void IAP_Cmd_Check_Init(void)
{
    memset(s_iap_cmd_buf, 0, IAP_CMD_LEN);
    s_iap_cmd_last_tick = 0;
    s_iap_upgrade_flag = 0;
    s_iap_version_flag = 0;
    s_iap_rx_count = 0;
}

void IAP_Cmd_Receive_Byte(uint8_t byte)
{
    memmove(s_iap_cmd_buf, s_iap_cmd_buf + 1, IAP_CMD_LEN - 1);
    s_iap_cmd_buf[IAP_CMD_LEN - 1] = byte;

    s_iap_rx_count++;
    s_iap_cmd_last_tick = Usart1_GetTick();

    if(s_iap_rx_count < IAP_CMD_LEN) return;

    s_iap_upgrade_flag = memcmp(s_iap_cmd_buf, upgrade_cmd, IAP_CMD_LEN) == 0;
    s_iap_version_flag = memcmp(s_iap_cmd_buf, version_cmd, IAP_CMD_LEN) == 0;
}

uint8_t IAP_Cmd_Is_Matched(void) { return s_iap_upgrade_flag; }
uint8_t Version_Cmd_Is_Matched(void) { return s_iap_version_flag; }

void IAP_Cmd_Timeout_Handler(void)
{
    if(s_iap_rx_count > 0 && s_iap_rx_count < IAP_CMD_LEN)
    {
        if((Usart1_GetTick() - s_iap_cmd_last_tick) > 500)
            s_iap_rx_count = 0;
    }
}

// ==============================================
// IAP升级核心
// ==============================================
uint8_t IAP_Upgrade_Firmware(void)
{
    Xmodem_Receive_Status xmodem_res;
    uint32_t received_size = 0;

//    printf("\r\n==================== IAP固件升级 ====================\r\n");
		Usart1_SendByte(PRINT_IAP_TITLE);
    Usart1_IT_RX_Cmd(DISABLE);
    Erase_APP2();

    xmodem_res = Xmodem_ReceiveFirmware(FLASH_APP2_ADDR, APP_MAX_SIZE, &received_size);

    if(xmodem_res == XMODEM_SUCCESS)
    {
//        printf("[IAP] 程序升级完成，即将写入并跳转执行...\r\n");
				Usart1_SendByte(PRINT_IAP_UPDATE_FINISH);
        for(volatile uint32_t i = 0; i < 1000000; i++);
        return 0;
    }
    else
    {
//        printf("[IAP] 固件升级失败，错误码：%d\r\n", xmodem_res);
				Usart1_SendByte(PRINT_IAP_UPDATE_ERR);
//				Usart1_SendByte((xmodem_res >> 8) & 0xFF);
//				Usart1_SendByte(xmodem_res & 0xFF);
        IAP_Cmd_Check_Init();
        Usart1_IT_RX_Cmd(ENABLE);
        return xmodem_res;
    }
}

int IAP_Timeout(void)
{
    uint32_t start = sys_tick;
    while(1)
    {
        if(IAP_Cmd_Is_Matched())
        {
            s_iap_upgrade_flag = 0;
            Usart1_IT_RX_Cmd(DISABLE);
            Erase_APP2();
            STMFLASH_Write_NoCheck(APP2_FLAG_ADDR, (u16*)App2_Valid_Flag, 2);
//            printf("接收到升级指令，即将复位系统...\r\n");
						Usart1_SendByte(PRINT_CMD_RECEIVED_RST);
            for(volatile uint32_t i = 0; i < 1000000; i++);
            return 0;
        }

        if(sys_tick - start > 3000) return -1;  // 超时
    }
}

// ==============================================
// APP版本管理
// ==============================================
void APP_SetVersion(const char *version)
{
    u8 buf[APP_VERSION_STR_MAX] = {0};
    strncpy((char*)buf, version, APP_VERSION_STR_MAX-1);

    STMFLASH_Erase(APP_VERSION_PAGE_ADDR, 16);
    STMFLASH_Write_NoCheck(APP_VERSION_ADDR, (u16*)buf, APP_VERSION_STR_MAX/2);
}

void APP_GetVersion(char *version)
{
    u8 buf[APP_VERSION_STR_MAX] = {0};
    STMFLASH_Read(APP_VERSION_ADDR, (u16*)buf, APP_VERSION_STR_MAX/2);
    strcpy(version, (const char*)buf);
}

void APP_SendVersion(void)
{
    char ver[APP_VERSION_STR_MAX] = {0};
    APP_GetVersion(ver);
    printf("[VERSION] 当前APP版本: %s\r\n", ver);
    IAP_Cmd_Check_Init();
}