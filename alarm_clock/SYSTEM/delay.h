/**
 * @file    delay.h
 * @brief   SysTick 系统节拍与延时模块
 * @author  成员2
 */
#ifndef __DELAY_H
#define __DELAY_H

#include "stm32f4xx.h"

void     Delay_Init(void);          /* SysTick 每 1ms 中断一次 */
void     delay_ms(uint32_t ms);
void     delay_us(uint32_t us);
uint32_t millis(void);              /* 上电以来的毫秒数 */

#endif
