/**
 * @file    timer.h
 * @brief   TIM3 定时器模块: 100ms 节拍, 负责 LED 闪烁和闹铃响声节奏
 * @author  成员2
 */
#ifndef __TIMER_H
#define __TIMER_H

#include "stm32f4xx.h"

#define RING_TIMEOUT_S   60     /* 闹铃无人处理时, 60 秒后自动停止 */

void    TIM3_Init(void);
void    Ring_Start(void);
void    Ring_Stop(void);
uint8_t Ring_IsActive(void);

#endif
