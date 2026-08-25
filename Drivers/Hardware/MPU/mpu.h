/**
 * @file        mpu.h
 * @version     V1.0
 * @brief       MPU 内存保护单元配置头文件
 */

#ifndef __MPU_H
#define __MPU_H

#include "./SYSTEM/sys/sys.h"


/******************************************************************************************/

uint8_t mpu_set_protection(uint32_t baseaddr, uint32_t size, uint32_t rnum, uint8_t de, uint8_t ap, uint8_t sen, uint8_t cen, uint8_t ben);   /* 配置某个存储区域的 MPU 保护 */
void mpu_memory_protection(void);   /* 配置需要保护的存储区域 */

#endif
