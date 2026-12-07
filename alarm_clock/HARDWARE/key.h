/**
 * @file    key.h
 * @brief   按键外部中断 (EXTI) 模块
 * @author  成员3
 *
 * KEY0  = PE4 (按下为低) : 减
 * KEY1  = PE3 (按下为低) : 加
 * KEY2  = PE2 (按下为低) : 切换设置模式
 * WK_UP = PA0 (按下为高) : 停止闹铃 / 开关闹钟
 */
#ifndef __KEY_H
#define __KEY_H

#include "stm32f4xx.h"

#define KEY_NONE    0
#define KEY0_PRES   1
#define KEY1_PRES   2
#define KEY2_PRES   3
#define WKUP_PRES   4

#define KEY_DEBOUNCE_MS  200

void    KEY_Init(void);
uint8_t Key_GetEvent(void);   /* 取出一个按键事件, 无事件返回 KEY_NONE */

#endif
