/**
 * @file    main.c
 * @brief   基于 STM32F407 的数字闹钟 —— 主程序 (系统集成)
 * @author  成员2
 *
 * 使用的接口: RCC 时钟、SysTick、GPIO、EXTI/NVIC 中断、TIM3 定时器、
 *             RTC 实时时钟与闹钟、USART1 串口、I2C (AT24C02)
 *
 * 中断优先级 (NVIC 分组 2: 2 位抢占, 2 位响应):
 *   USART1_IRQn     抢占 1, 响应 0   串口接收不能丢数据
 *   RTC_Alarm_IRQn  抢占 1, 响应 1   闹钟
 *   EXTI0/2/3/4     抢占 2, 响应 0   按键
 *   TIM3_IRQn       抢占 3, 响应 0   100ms 节拍
 *   SysTick         最低优先级       1ms 计时
 *
 * 按键操作:
 *   KEY2  切换模式: 正常 -> 设置时 -> 设置分 -> 设置闹钟时 -> 设置闹钟分 -> 正常
 *   KEY1  当前设置项 +1
 *   KEY0  当前设置项 -1
 *   WK_UP 闹铃响时: 停止闹铃; 正常模式: 开/关闹钟; 设置模式: 取消设置
 */
#include "stm32f4xx.h"
#include <stdio.h>
#include "clock.h"
#include "delay.h"
#include "usart.h"
#include "led.h"
#include "timer.h"
#include "key.h"
#include "rtc.h"
#include "myiic.h"
#include "at24c02.h"
#include "command.h"

typedef enum {
    MODE_NORMAL = 0,
    MODE_SET_HOUR,
    MODE_SET_MIN,
    MODE_SET_ALARM_HOUR,
    MODE_SET_ALARM_MIN,
    MODE_COUNT
} Mode_t;

static const char *const s_mode_name[MODE_COUNT] = {
    "NORMAL", "SET HOUR", "SET MINUTE", "SET ALARM HOUR", "SET ALARM MINUTE"
};

static Mode_t  s_mode = MODE_NORMAL;
static uint8_t s_edit_h, s_edit_m;     /* 设置模式下正在修改的值 */

/* 在 [0, max] 范围内循环加减 */
static uint8_t wrap_add(uint8_t v, int8_t delta, uint8_t max)
{
    int16_t r = (int16_t)v + delta;
    if (r > max) r = 0;
    if (r < 0)   r = max;
    return (uint8_t)r;
}

static void show_edit(void)
{
    printf("[%s] %02u:%02u\r\n", s_mode_name[s_mode], s_edit_h, s_edit_m);
}

static void save_alarm(void)
{
    Alarm_Apply();
    if (AlarmCfg_Save(&g_alarm) != 0) {
        printf("Warning: EEPROM write failed\r\n");
    }
}

/* KEY2: 进入下一个模式, 离开某一设置步骤时保存结果 */
static void next_mode(void)
{
    uint8_t h, m, s;

    switch (s_mode) {
    case MODE_NORMAL:                    /* 开始设置时间 */
        RTC_GetTimeHMS(&h, &m, &s);
        s_edit_h = h;
        s_edit_m = m;
        break;
    case MODE_SET_MIN:                   /* 时间设置完成 -> 写入 RTC */
        RTC_SetTimeHMS(s_edit_h, s_edit_m, 0);
        printf("Time saved %02u:%02u:00\r\n", s_edit_h, s_edit_m);
        s_edit_h = g_alarm.hour;         /* 接着设置闹钟 */
        s_edit_m = g_alarm.min;
        break;
    case MODE_SET_ALARM_MIN:             /* 闹钟设置完成 -> 写入 RTC 并保存到 EEPROM */
        g_alarm.hour   = s_edit_h;
        g_alarm.min    = s_edit_m;
        g_alarm.sec    = 0;
        g_alarm.enable = 1;
        save_alarm();
        printf("Alarm saved %02u:%02u:00 ON\r\n", s_edit_h, s_edit_m);
        break;
    default:
        break;
    }

    s_mode = (Mode_t)((s_mode + 1) % MODE_COUNT);
    if (s_mode == MODE_NORMAL) {
        printf("[NORMAL]\r\n");
    } else {
        show_edit();
    }
}

static void adjust(int8_t delta)
{
    switch (s_mode) {
    case MODE_SET_HOUR:
    case MODE_SET_ALARM_HOUR:
        s_edit_h = wrap_add(s_edit_h, delta, 23);
        break;
    case MODE_SET_MIN:
    case MODE_SET_ALARM_MIN:
        s_edit_m = wrap_add(s_edit_m, delta, 59);
        break;
    default:
        return;                          /* 正常模式下加减键无作用 */
    }
    show_edit();
}

static void handle_key(uint8_t key)
{
    switch (key) {
    case KEY2_PRES:
        if (!Ring_IsActive()) next_mode();
        break;
    case KEY1_PRES:
        adjust(+1);
        break;
    case KEY0_PRES:
        adjust(-1);
        break;
    case WKUP_PRES:
        if (Ring_IsActive()) {
            Ring_Stop();
            printf("Alarm stopped\r\n");
        } else if (s_mode != MODE_NORMAL) {
            s_mode = MODE_NORMAL;
            printf("Setting cancelled\r\n");
        } else {
            g_alarm.enable = !g_alarm.enable;
            save_alarm();
            printf("Alarm %s\r\n", g_alarm.enable ? "ON" : "OFF");
        }
        break;
    default:
        break;
    }
}

int main(void)
{
    char    line[USART_LINE_MAX];
    uint8_t h, m, s, last_s = 0xFF;
    uint8_t key, rtc_state, clk_state;

    /* ---------- 1. 系统初始化 ---------- */
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
    clk_state = Clock_Init();            /* RCC: 168MHz */
    Delay_Init();                        /* SysTick: 1ms */
    LED_Init();                          /* GPIO: LED + 蜂鸣器 */
    USART1_Init(115200);                 /* USART1 */

    printf("\r\n===== STM32F407 Digital Alarm Clock =====\r\n");
    if (clk_state) printf("Warning: HSE failed, running on HSI\r\n");
    Clock_Report();

    /* ---------- 2. I2C + EEPROM ---------- */
    IIC_Init();
    if (AT24_Check() != 0) {
        printf("Warning: AT24C02 not found, alarm will not be saved\r\n");
    }

    /* ---------- 3. RTC 与闹钟 ---------- */
    rtc_state = RTC_Clock_Init();
    if (rtc_state == 1) printf("Warning: LSE failed, RTC uses LSI\r\n");
    if (rtc_state == 2) printf("Error: RTC init failed\r\n");
    RTC_Alarm_IT_Init();
    if (AlarmCfg_Load(&g_alarm) == 0) {
        printf("Alarm loaded from EEPROM\r\n");
    }
    Alarm_Apply();

    /* ---------- 4. 定时器与按键中断 ---------- */
    TIM3_Init();
    KEY_Init();

    Cmd_PrintHelp();

    /* ---------- 5. 主循环 ---------- */
    while (1) {
        /* 5.1 串口命令 */
        if (USART1_GetLine(line, sizeof(line))) {
            Cmd_Execute(line);
        }

        /* 5.2 按键事件 */
        while ((key = Key_GetEvent()) != KEY_NONE) {
            handle_key(key);
        }

        /* 5.3 闹钟到点 */
        if (g_rtc_alarm_flag) {
            g_rtc_alarm_flag = 0;
            if (g_alarm.enable) {
                Ring_Start();
                printf("*** ALARM %02u:%02u:%02u ***  press WK_UP or type STOP\r\n",
                       g_alarm.hour, g_alarm.min, g_alarm.sec);
            }
        }

        /* 5.4 每秒在串口显示一次时间 (设置模式下不刷屏) */
        RTC_GetTimeHMS(&h, &m, &s);
        if (s != last_s) {
            last_s = s;
            if (s_mode == MODE_NORMAL) {
                printf("%02u:%02u:%02u  Alarm %02u:%02u %s\r\n",
                       h, m, s, g_alarm.hour, g_alarm.min,
                       g_alarm.enable ? "ON" : "OFF");
            }
        }

        /* 5.5 LED1 指示闹钟是否开启 */
        LED1_Set(g_alarm.enable);

        delay_ms(10);
    }
}
