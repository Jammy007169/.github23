/**
 * @file    rtc.c
 * @brief   RTC 实时时钟与闹钟 (Alarm A) 模块
 * @author  成员1
 *
 * RTC 时钟源: 外部低速晶振 LSE 32.768kHz
 *   1Hz = 32768 / (异步分频 127+1) / (同步分频 255+1)
 * RTC 位于备份域, 只要有备份电池, 掉电后时间继续走。
 * 用备份寄存器 BKP_DR0 记录 "已经初始化过", 复位后不再重设时间。
 *
 * 闹钟: Alarm A 屏蔽日期, 每天到设定时间触发一次,
 *       中断经 EXTI 线 17 进入 RTC_Alarm_IRQHandler。
 */
#include "rtc.h"
#include "delay.h"

#define RTC_INIT_FLAG     0x5051
#define LSE_TIMEOUT_MS    3000

AlarmCfg_t       g_alarm          = {7, 0, 0, 0};
volatile uint8_t g_rtc_alarm_flag = 0;

uint8_t RTC_Clock_Init(void)
{
    RTC_InitTypeDef rtc;
    RTC_DateTypeDef date;
    uint32_t        t;
    uint8_t         ret = 0;

    /* 访问备份域前需要打开 PWR 时钟并解除写保护 */
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_PWR, ENABLE);
    PWR_BackupAccessCmd(ENABLE);

    if (RTC_ReadBackupRegister(RTC_BKP_DR0) == RTC_INIT_FLAG) {
        RTC_WaitForSynchro();           /* 已初始化过: 等待影子寄存器同步即可 */
        return 0;
    }

    /* 第一次上电: 启动 LSE */
    RCC_LSEConfig(RCC_LSE_ON);
    for (t = 0; t < LSE_TIMEOUT_MS; t += 10) {
        if (RCC_GetFlagStatus(RCC_FLAG_LSERDY) == SET) break;
        delay_ms(10);
    }

    if (RCC_GetFlagStatus(RCC_FLAG_LSERDY) == SET) {
        RCC_RTCCLKConfig(RCC_RTCCLKSource_LSE);
        rtc.RTC_AsynchPrediv = 0x7F;    /* 32768 / 128 = 256Hz */
        rtc.RTC_SynchPrediv  = 0xFF;    /* 256 / 256   = 1Hz   */
    } else {
        /* LSE 起振失败: 改用内部 LSI (约 32kHz, 精度较低) */
        RCC_LSICmd(ENABLE);
        while (RCC_GetFlagStatus(RCC_FLAG_LSIRDY) == RESET);
        RCC_RTCCLKConfig(RCC_RTCCLKSource_LSI);
        rtc.RTC_AsynchPrediv = 0x7F;    /* 32000 / 128 = 250Hz */
        rtc.RTC_SynchPrediv  = 249;     /* 250 / 250   = 1Hz   */
        ret = 1;
    }
    RCC_RTCCLKCmd(ENABLE);
    RTC_WaitForSynchro();

    rtc.RTC_HourFormat = RTC_HourFormat_24;
    if (RTC_Init(&rtc) == ERROR) {
        return 2;
    }

    /* 默认时间 12:00:00, 日期 2026-12-07 星期一 */
    RTC_SetTimeHMS(12, 0, 0);
    date.RTC_Year    = 26;
    date.RTC_Month   = RTC_Month_December;
    date.RTC_Date    = 7;
    date.RTC_WeekDay = RTC_Weekday_Monday;
    RTC_SetDate(RTC_Format_BIN, &date);

    RTC_WriteBackupRegister(RTC_BKP_DR0, RTC_INIT_FLAG);
    return ret;
}

ErrorStatus RTC_SetTimeHMS(uint8_t h, uint8_t m, uint8_t s)
{
    RTC_TimeTypeDef t;
    t.RTC_Hours   = h;
    t.RTC_Minutes = m;
    t.RTC_Seconds = s;
    t.RTC_H12     = RTC_H12_AM;
    return RTC_SetTime(RTC_Format_BIN, &t);
}

void RTC_GetTimeHMS(uint8_t *h, uint8_t *m, uint8_t *s)
{
    RTC_TimeTypeDef t;
    RTC_DateTypeDef d;

    RTC_GetTime(RTC_Format_BIN, &t);
    /* 注意: 读 TR 后影子寄存器被锁定, 必须再读 DR 才会解锁, 否则时间不再更新 */
    RTC_GetDate(RTC_Format_BIN, &d);

    *h = t.RTC_Hours;
    *m = t.RTC_Minutes;
    *s = t.RTC_Seconds;
}

void RTC_Alarm_IT_Init(void)
{
    EXTI_InitTypeDef exti;
    NVIC_InitTypeDef nvic;

    /* RTC 闹钟中断连接在 EXTI 线 17, 上升沿 */
    EXTI_ClearITPendingBit(EXTI_Line17);
    exti.EXTI_Line    = EXTI_Line17;
    exti.EXTI_Mode    = EXTI_Mode_Interrupt;
    exti.EXTI_Trigger = EXTI_Trigger_Rising;
    exti.EXTI_LineCmd = ENABLE;
    EXTI_Init(&exti);

    nvic.NVIC_IRQChannel                   = RTC_Alarm_IRQn;
    nvic.NVIC_IRQChannelPreemptionPriority = 1;
    nvic.NVIC_IRQChannelSubPriority        = 1;
    nvic.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&nvic);
}

void Alarm_Apply(void)
{
    RTC_AlarmTypeDef alarm;

    RTC_ITConfig(RTC_IT_ALRA, DISABLE);
    RTC_AlarmCmd(RTC_Alarm_A, DISABLE);     /* 修改闹钟前必须先关闭 */
    if (!g_alarm.enable) {
        return;
    }

    alarm.RTC_AlarmTime.RTC_Hours   = g_alarm.hour;
    alarm.RTC_AlarmTime.RTC_Minutes = g_alarm.min;
    alarm.RTC_AlarmTime.RTC_Seconds = g_alarm.sec;
    alarm.RTC_AlarmTime.RTC_H12     = RTC_H12_AM;
    alarm.RTC_AlarmDateWeekDay      = 1;
    alarm.RTC_AlarmDateWeekDaySel   = RTC_AlarmDateWeekDaySel_Date;
    alarm.RTC_AlarmMask             = RTC_AlarmMask_DateWeekDay;   /* 忽略日期: 每天响 */
    RTC_SetAlarm(RTC_Format_BIN, RTC_Alarm_A, &alarm);

    RTC_ClearITPendingBit(RTC_IT_ALRA);
    EXTI_ClearITPendingBit(EXTI_Line17);
    RTC_ITConfig(RTC_IT_ALRA, ENABLE);
    RTC_AlarmCmd(RTC_Alarm_A, ENABLE);
}

/* RTC 闹钟中断服务函数 */
void RTC_Alarm_IRQHandler(void)
{
    if (RTC_GetITStatus(RTC_IT_ALRA) != RESET) {
        RTC_ClearITPendingBit(RTC_IT_ALRA);
        g_rtc_alarm_flag = 1;           /* 只置标志, 响铃由主循环启动 */
    }
    EXTI_ClearITPendingBit(EXTI_Line17);
}
