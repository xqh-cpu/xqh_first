#ifndef SM4_H
#define SM4_H

#include "stm32f10x.h"
#include <stdint.h>
#include <stddef.h>

/**
 * @brief SM4加密单块数据 (16字节)
 * 
 * @param cipher 输出缓冲区 (至少16字节)
 * @param plain 输入明文 (16字节)
 * @param rk 轮密钥数组 (32个uint32_t元素)
 */
void SM4_EncryptBlock(uint8_t cipher[16], const uint8_t plain[16], const uint32_t rk[32]);

/**
 * @brief SM4解密单块数据 (16字节)
 * 
 * @param plain 输出缓冲区 (至少16字节)
 * @param cipher 输入密文 (16字节)
 * @param rk 轮密钥数组 (32个uint32_t元素)
 */
void SM4_DecryptBlock(uint8_t plain[16], const uint8_t cipher[16], const uint32_t rk[32]);

/**
 * @brief 设置SM4密钥，生成轮密钥
 * 
 * @param rk 输出轮密钥数组 (32个uint32_t元素)
 * @param key 输入密钥 (16字节)
 */
void SM4_SetKey(uint32_t rk[32], const uint8_t key[16]);

/**
 * @brief 加密文件（PKCS#7填充）
 * 
 * @param input_file 输入文件路径
 * @param output_file 输出文件路径
 * @param key 加密密钥 (16字节)
 * @return int 成功返回0，失败返回-1
 */
int SM4_EncryptFile(const char* input_file, const char* output_file, const uint8_t key[16]);

/**
 * @brief 解密文件（去除PKCS#7填充）
 * 
 * @param input_file 输入文件路径
 * @param output_file 输出文件路径
 * @param key 解密密钥 (16字节)
 * @return int 成功返回0，失败返回-1
 */
int SM4_DecryptFile(const char* input_file, const char* output_file, const uint8_t key[16]);


// PKCS#7填充
void pkcs7_pad(uint8_t *block, size_t data_len, size_t block_size);

// 去除PKCS#7填充
size_t pkcs7_unpad(uint8_t *block, size_t block_size);


#endif // SM4_H