/**
 * @file    clock.h
 * @brief   系统时钟 (RCC) 配置模块
 * @author  成员2
 */
#ifndef __CLOCK_H
#define __CLOCK_H

#include "stm32f4xx.h"

/* 开发板外部晶振为 8MHz，工程中必须定义 HSE_VALUE=8000000 */
#if (HSE_VALUE != 8000000)
#error "请在 Keil 的 C/C++ 宏定义中加入 HSE_VALUE=8000000 (开发板晶振为 8MHz)"
#endif

uint8_t Clock_Init(void);   /* 配置系统时钟为 168MHz，成功返回 0 */
void    Clock_Report(void); /* 通过串口打印各总线时钟频率 */

#endif
