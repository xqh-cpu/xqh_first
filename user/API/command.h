#ifndef _COMMAND_H_
#define _COMMAND_H_

#include "stm32f10x.h"
// 分区与启动提示 0x20~0x25
#define PRINT_INFO_START        0x20    // ====================================
#define PRINT_RUN_APP1          0x21    // 当前运行分区: APP1 (0x%08X)
#define PRINT_BACKUP_APP2       0x22    // 升级备份分区: APP2 (0x%08X)
#define PRINT_SEND_CMD          0x23    // 请发送十六进制指令: AA 55 01 FF 进入升级模式，3 秒时间确认是否需要更新程序
//#define PRINT_INFO_END          0x24    // ====================================
//#define PRINT_WAIT_3S           0x25    // 3 秒时间确认是否需要更新程序

// 更新与回退 0x26~0x2A
#define PRINT_UPDATE_NEED       0x26    // 有程序需要更新,开始更新
#define PRINT_UPDATE_ERROR      0x27    // 程序更新出错！！！
#define PRINT_ROLLBACK          0x28    // 执行原有程序回退
#define PRINT_ROLLBACK_NONE     0x29    // 没有可回退的原程序，系统停止！！！
#define PRINT_NO_UPDATE         0x2A    // 没有新的程序,执行原有程序

// 固件更新与跳转 0x2B~0x30
#define PRINT_START_FW_UPDATE   0x2B    // 开始更新固件...
#define PRINT_FW_UPDATE_PROGRESS 0x2C   // 正在更新固件 %d...（后跟2字节进度）
#define PRINT_FW_UPDATE_OK      0x2D    // 固件更新完成!
#define PRINT_JUMP_USER_APP     0x2E    // 开始执行FLASH用户代码!!
#define PRINT_JUMP_APP1_OK      0x2F    // 成功跳转APP1区域执行
#define PRINT_LOAD_APP_FAILED   0x30    // APP程序加载失败!

// IAP 与版本 0x31~0x35
#define PRINT_IAP_TITLE         0x31    // ==================== IAP固件升级 ====================
#define PRINT_IAP_UPDATE_FINISH 0x32    // [IAP] 程序升级完成，即将写入并跳转执行...
#define PRINT_IAP_UPDATE_ERR    0x33    // [IAP] 固件升级失败，错误码：%d（后跟2字节错误码）
#define PRINT_CMD_RECEIVED_RST  0x34    // 接收到升级指令，即将复位系统...
//#define PRINT_APP_VERSION       0x35    // [VERSION] 当前APP版本: %s（后跟字符串）

// XModem 相关 0x36~0x37
#define PRINT_XMODEM_START      0x36    // [XModem] 启动固件接收...
//#define PRINT_XMODEM_SEND_CHAR  0x37    // [XModem] 发送启动字符'%c'，请求CRC16模式（后跟1字节字符）

#endif