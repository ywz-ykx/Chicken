/**
 * @file        mpu.c
 * @version     V1.0
 * @brief       MPU 内存保护单元配置
 */

#include "./Hardware/MPU/mpu.h"
#include "./SYSTEM/usart/usart.h"
#include "./SYSTEM/delay/delay.h"


/**
 * @brief       配置某个存储区域的 MPU 保护属性
 * @param       baseaddr: MPU 保护区域基地址 (首地址)
 * @param       size: MPU 保护区域大小 (必须是 32 的倍数, 单位为字节), 参考: CORTEX_MPU_Region_Size
 * @param       rnum: MPU 保护区域编号, 范围: 0~7, 最多支持 8 个保护区域
 * @param       de: 是否禁止指令执行; 0=允许; 1=禁止
 * @param       ap: 访问权限, 参考: CORTEX_MPU_Region_Permission_Attributes
 *   @arg       MPU_REGION_NO_ACCESS: 无访问 (特权 & 用户均不可访问)
 *   @arg       MPU_REGION_PRIV_RW: 仅支持特权读写
 *   @arg       MPU_REGION_PRIV_RW_URO: 禁止用户写, 特权可读写
 *   @arg       MPU_REGION_FULL_ACCESS: 全访问 (特权 & 用户均可访问)
 *   @arg       MPU_REGION_PRIV_RO: 仅支持特权读
 *   @arg       MPU_REGION_PRIV_RO_URO: 仅特权 & 用户只读
 * @note        参考: STM32H7 参考手册, 4.6.6 节, Table 93
 * @param       sen: 是否允许共享; MPU_ACCESS_NOT_SHAREABLE=不共享; MPU_ACCESS_SHAREABLE=共享
 * @param       cen: 是否允许 Cache; MPU_ACCESS_NOT_CACHEABLE=不缓存; MPU_ACCESS_CACHEABLE=缓存
 * @param       ben: 是否允许缓冲; MPU_ACCESS_NOT_BUFFERABLE=不缓冲; MPU_ACCESS_BUFFERABLE=缓冲
 * @retval      0: 成功; 其他: 失败
 */
uint8_t mpu_set_protection(uint32_t baseaddr, uint32_t size, uint32_t rnum, uint8_t de, uint8_t ap, uint8_t sen, uint8_t cen, uint8_t ben)
{
    MPU_Region_InitTypeDef mpu_region_init_handle;
    HAL_MPU_Disable();                                         /* 配置 MPU 之前先关闭 MPU */

    mpu_region_init_handle.Enable = MPU_REGION_ENABLE;         /* 使能该保护区域 */
    mpu_region_init_handle.Number = rnum;                      /* 设置保护区域编号 */
    mpu_region_init_handle.BaseAddress = baseaddr;             /* 设置基地址 */
    mpu_region_init_handle.Size = size;                        /* 设置保护区域大小 */
    mpu_region_init_handle.SubRegionDisable = 0X00;            /* 不禁用子区域 */
    mpu_region_init_handle.TypeExtField = MPU_TEX_LEVEL0;      /* 设置类型扩展为 level0 */
    mpu_region_init_handle.AccessPermission = (uint8_t)ap;     /* 设置访问权限 */
    mpu_region_init_handle.DisableExec = de;                   /* 是否禁止指令执行 */
    mpu_region_init_handle.IsShareable = sen;                  /* 是否允许共享 */
    mpu_region_init_handle.IsCacheable = cen;                  /* 是否允许 Cache */
    mpu_region_init_handle.IsBufferable = ben;                 /* 是否允许缓冲 */
    HAL_MPU_ConfigRegion(&mpu_region_init_handle);             /* 配置 MPU */
    HAL_MPU_Enable(MPU_PRIVILEGED_DEFAULT);                    /* 开启 MPU */
    return 0;
}

/**
 * @brief       配置需要保护的存储区域
 * @note        务必对所有存储区域做 MPU 保护, 否则可能导致程序运行异常
 *              (如屏幕显示花屏、读取数据出错等)
 * @param       无
 * @retval      无
 */
void mpu_memory_protection(void)
{
    /* DTCM: 128KB */
    mpu_set_protection( 0x20000000,                 /* 基地址 */
                        MPU_REGION_SIZE_128KB,      /* 大小 */
                        MPU_REGION_NUMBER1, 0,      /* 区域编号1, 允许指令执行 */
                        MPU_REGION_FULL_ACCESS,     /* 全访问 */
                        MPU_ACCESS_NOT_SHAREABLE,   /* 禁止共享 */
                        MPU_ACCESS_CACHEABLE,       /* 允许 Cache */
                        MPU_ACCESS_BUFFERABLE);     /* 允许缓冲 */

    /* AXI SRAM: 512KB */
    mpu_set_protection( 0x24000000,
                        MPU_REGION_SIZE_512KB,
                        MPU_REGION_NUMBER2, 0,
                        MPU_REGION_FULL_ACCESS,
                        MPU_ACCESS_NOT_SHAREABLE,
                        MPU_ACCESS_CACHEABLE,
                        MPU_ACCESS_BUFFERABLE);

    /* SRAM1~SRAM3: 512KB */
    mpu_set_protection( 0x30000000,
                        MPU_REGION_SIZE_512KB,
                        MPU_REGION_NUMBER3, 0,
                        MPU_REGION_FULL_ACCESS,
                        MPU_ACCESS_NOT_SHAREABLE,
                        MPU_ACCESS_CACHEABLE,
                        MPU_ACCESS_BUFFERABLE);

    /* SRAM4: 64KB */
    mpu_set_protection( 0x38000000,
                        MPU_REGION_SIZE_64KB,
                        MPU_REGION_NUMBER4, 0,
                        MPU_REGION_FULL_ACCESS,
                        MPU_ACCESS_NOT_SHAREABLE,
                        MPU_ACCESS_CACHEABLE,
                        MPU_ACCESS_BUFFERABLE);

    /* FMC Bank (MCU LCD 所在区域): 64MB */
    mpu_set_protection( 0x60000000,
                        MPU_REGION_SIZE_64MB,
                        MPU_REGION_NUMBER5, 0,
                        MPU_REGION_FULL_ACCESS,
                        MPU_ACCESS_NOT_SHAREABLE,
                        MPU_ACCESS_NOT_CACHEABLE,   /* 禁止 Cache */
                        MPU_ACCESS_NOT_BUFFERABLE); /* 禁止缓冲 */

    /* SDRAM 区域: 32MB */
    mpu_set_protection( 0xC0000000,
                        MPU_REGION_SIZE_32MB,
                        MPU_REGION_NUMBER6, 0,
                        MPU_REGION_FULL_ACCESS,
                        MPU_ACCESS_NOT_SHAREABLE,
                        MPU_ACCESS_CACHEABLE,
                        MPU_ACCESS_BUFFERABLE);

    /* NAND Flash 区域: 256MB */
    mpu_set_protection( 0x80000000,
                        MPU_REGION_SIZE_256MB,
                        MPU_REGION_NUMBER7, 1,      /* 区域编号7, 禁止指令执行 */
                        MPU_REGION_FULL_ACCESS,
                        MPU_ACCESS_NOT_SHAREABLE,
                        MPU_ACCESS_NOT_CACHEABLE,
                        MPU_ACCESS_NOT_BUFFERABLE);
}


/**
 * @brief       MemManage 存储器管理错误中断处理
 * @note        进入该中断后无法恢复, 打印错误信息后软件复位
 * @param       无
 * @retval      无
 */
void MemManage_Handler(void)
{
    printf("Mem Access Error!!\r\n");
    delay_ms(1000);
    printf("Soft Reseting...\r\n");
    delay_ms(1000);
    NVIC_SystemReset();                 /* 软件复位 */
}
