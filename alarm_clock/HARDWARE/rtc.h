/**
 * @file    rtc.h
 * @brief   RTC 实时时钟与闹钟 (Alarm A) 模块
 * @author  成员1
 */
#ifndef __RTC_H
#define __RTC_H

#include "stm32f4xx.h"

/* 闹钟设置 */
typedef struct {
    uint8_t hour;
    uint8_t min;
    uint8_t sec;
    uint8_t enable;     /* 1 = 闹钟开启 */
} AlarmCfg_t;

extern AlarmCfg_t       g_alarm;           /* 当前闹钟设置 */
extern volatile uint8_t g_rtc_alarm_flag;  /* 闹钟中断标志, 主循环处理 */

uint8_t     RTC_Clock_Init(void);    /* 0=LSE 正常, 1=LSE 失败改用 LSI, 2=失败 */
ErrorStatus RTC_SetTimeHMS(uint8_t h, uint8_t m, uint8_t s);
void        RTC_GetTimeHMS(uint8_t *h, uint8_t *m, uint8_t *s);
void        RTC_Alarm_IT_Init(void);
void        Alarm_Apply(void);       /* 把 g_alarm 写入 RTC Alarm A */

#endif
