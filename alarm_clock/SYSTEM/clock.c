/**
 * @file    clock.c
 * @brief   系统时钟 (RCC) 配置模块
 * @author  成员2
 *
 * 时钟树:
 *   HSE 25MHz -> PLL (M=25, N=336, P=2, Q=7)     (实验箱核心板晶振 25MHz)
 *   SYSCLK = 25MHz / 25 * 336 / 2 = 168MHz
 *   HCLK  = 168MHz (AHB)
 *   PCLK1 =  42MHz (APB1, 定时器时钟 84MHz)
 *   PCLK2 =  84MHz (APB2, 定时器时钟 168MHz)
 */
#include "clock.h"
#include <stdio.h>

#define HSE_PLL_M   (HSE_VALUE / 1000000)   /* VCO 输入 = 1MHz */
#define HSE_PLL_N   336
#define HSE_PLL_P   2
#define HSE_PLL_Q   7

uint8_t Clock_Init(void)
{
    /* 1. 先切换到内部 HSI，才能安全地重新配置 PLL */
    RCC_HSICmd(ENABLE);
    while (RCC_GetFlagStatus(RCC_FLAG_HSIRDY) == RESET);
    RCC_SYSCLKConfig(RCC_SYSCLKSource_HSI);
    while (RCC_GetSYSCLKSource() != 0x00);
    RCC_PLLCmd(DISABLE);

    /* 2. 打开外部晶振 HSE */
    RCC_HSEConfig(RCC_HSE_ON);
    if (RCC_WaitForHSEStartUp() != SUCCESS) {
        SystemCoreClockUpdate();        /* HSE 启动失败: 继续使用 HSI 16MHz */
        return 1;
    }

    /* 3. 168MHz 需要电压调节器 Scale1 */
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_PWR, ENABLE);
    PWR_MainRegulatorModeConfig(PWR_Regulator_Voltage_Scale1);

    /* 4. 总线分频: AHB/1, APB2/2, APB1/4 */
    RCC_HCLKConfig(RCC_SYSCLK_Div1);
    RCC_PCLK2Config(RCC_HCLK_Div2);
    RCC_PCLK1Config(RCC_HCLK_Div4);

    /* 5. 配置并打开 PLL */
    RCC_PLLConfig(RCC_PLLSource_HSE, HSE_PLL_M, HSE_PLL_N, HSE_PLL_P, HSE_PLL_Q);
    RCC_PLLCmd(ENABLE);
    {   /* PLL 超时保护: 晶振频率不符时不再死等, 退回 HSI 继续运行 */
        uint32_t t = 0x200000;
        while (RCC_GetFlagStatus(RCC_FLAG_PLLRDY) == RESET) {
            if (--t == 0) {
                RCC_PLLCmd(DISABLE);
                SystemCoreClockUpdate();
                return 1;
            }
        }
    }

    /* 6. 提高频率之前先设置 Flash 等待周期 (168MHz/3.3V 需要 5WS) */
    FLASH_SetLatency(FLASH_Latency_5);
    FLASH_PrefetchBufferCmd(ENABLE);
    FLASH_InstructionCacheCmd(ENABLE);
    FLASH_DataCacheCmd(ENABLE);

    /* 7. 切换系统时钟到 PLL */
    RCC_SYSCLKConfig(RCC_SYSCLKSource_PLLCLK);
    while (RCC_GetSYSCLKSource() != 0x08);

    SystemCoreClockUpdate();            /* 更新全局变量 SystemCoreClock */
    return 0;
}

void Clock_Report(void)
{
    RCC_ClocksTypeDef clk;
    RCC_GetClocksFreq(&clk);
    printf("SYSCLK=%luMHz HCLK=%luMHz PCLK1=%luMHz PCLK2=%luMHz\r\n",
           (unsigned long)(clk.SYSCLK_Frequency / 1000000),
           (unsigned long)(clk.HCLK_Frequency   / 1000000),
           (unsigned long)(clk.PCLK1_Frequency  / 1000000),
           (unsigned long)(clk.PCLK2_Frequency  / 1000000));
}
