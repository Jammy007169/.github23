/**
 * @file    clock.h
 * @brief   系统时钟 (RCC) 配置模块
 * @author  成员2
 */
#ifndef __CLOCK_H
#define __CLOCK_H

#include "stm32f4xx.h"

/* 外部晶振频率由 stm32f4xx.h 中的 HSE_VALUE 决定 (实验箱核心板为 25MHz)。
 * PLL_M = HSE 的 MHz 数, 使 VCO 输入恒为 1MHz, 因此晶振必须是整数 MHz。 */

uint8_t Clock_Init(void);   /* 配置系统时钟为 168MHz，成功返回 0 */
void    Clock_Report(void); /* 通过串口打印各总线时钟频率 */

#endif
