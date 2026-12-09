/**
 * @file    main.c
 * @brief   基于 STM32F407 的智能环境监测与数据记录系统 (YC-ARM-II 实验箱)
 *
 * 功能:
 *   1. DHT11 每秒采集温度/湿度, LCD 显示日期、时间、温湿度、阈值和状态
 *   2. RTC 实时时钟 (日期 + 时间)
 *   3. 温度或湿度超过阈值 -> LED 闪烁 + 蜂鸣器报警, LCD 显示 "STATUS: ALARM!"
 *   4. 按键: KEY0 切换模式 (正常 / 设温度阈值 / 设湿度阈值), KEY1 +1, KEY2 -1,
 *            WK_UP 报警静音 (静音只关蜂鸣器, LED 和 ALARM 字样保留)
 *   5. AT24C02 (I2C) 保存阈值, 掉电不丢失; 并记录最近 8 次报警事件 (数据记录)
 *   6. USART1 115200: 每秒输出一行 CSV 数据; 支持串口命令 (见 Cmd_Handle)
 *
 * 使用的接口: GPIO、EXTI/按键扫描、TIM3 定时中断、RTC、I2C(AT24C02)、
 *             单总线 (DHT11)、USART、LCD (FSMC)
 *
 * 本文件基于实验箱自带例程的驱动 (正点原子风格函数名)。
 * 如果实验例程里的函数名不同, 只需修改下面 "驱动接口适配" 一节。
 */
#include "stm32f4xx.h"
#include "sys.h"
#include "delay.h"
#include "usart.h"
#include "led.h"
#include "beep.h"
#include "key.h"
#include "lcd.h"
#include "rtc.h"
#include "24cxx.h"
#include "dht11.h"
#include <stdio.h>
#include <string.h>

/* ======================= 驱动接口适配 (按例程 .h 修改) ======================= */
#define BOARD_DELAY_INIT()      delay_init(168)          /* SYSCLK = 168MHz       */
#define BOARD_UART_INIT()       uart_init(115200)
#define ALARM_LED_TOGGLE()      (LED0 = !LED0)           /* 报警指示灯             */
#define ALARM_LED_OFF()         (LED0 = 1)               /* 低电平点亮 -> 1 为灭   */
#define RUN_LED_TOGGLE()        (LED1 = !LED1)           /* 运行指示灯 (心跳)      */
#define BUZZER(on)              (BEEP = (on) ? 1 : 0)    /* 高电平响               */

#define K_MODE                  KEY0_PRES                /* 切换模式 */
#define K_UP                    KEY1_PRES                /* 阈值 +1  */
#define K_DOWN                  KEY2_PRES                /* 阈值 -1  */
#define K_MUTE                  WKUP_PRES                /* 静音     */
/* =========================================================================== */

/* ---------- EEPROM 地址分配 (AT24C02, 256 字节) ---------- */
#define EE_TEMP_LIMIT   0x00
#define EE_HUMI_LIMIT   0x01
#define EE_LOG_INDEX    0x02        /* 下一条记录写入位置 0..LOG_MAX-1 */
#define EE_LOG_COUNT    0x03        /* 已保存的记录条数                */
#define EE_LOG_BASE     0x10        /* 每条 6 字节: 月 日 时 分 温 湿   */
#define LOG_SIZE        6
#define LOG_MAX         8

/* ---------- 全局变量 ---------- */
uint8_t temp_val = 25, humi_val = 50;       /* 当前温湿度             */
uint8_t temp_limit = 30, humi_limit = 75;   /* 报警阈值               */
uint8_t sys_mode = 0;                       /* 0 正常 1 设温度 2 设湿度 */
uint8_t alarm_mute = 0;                     /* 1: 本次报警已静音      */
uint8_t alarm_on = 0;                       /* 1: 当前处于报警        */
uint8_t dht_ok = 0;                         /* DHT11 最近一次读取成功 */

volatile uint8_t  flag_100ms = 0;           /* TIM3 每 100ms 置 1     */

RTC_TimeTypeDef rtc_time;
RTC_DateTypeDef rtc_date;

/* ============================ TIM3: 100ms 节拍 ============================ */
void TIM3_Int_Init(u16 arr, u16 psc)
{
    TIM_TimeBaseInitTypeDef tim;
    NVIC_InitTypeDef nvic;

    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3, ENABLE);
    tim.TIM_Period        = arr;
    tim.TIM_Prescaler     = psc;
    tim.TIM_CounterMode   = TIM_CounterMode_Up;
    tim.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseInit(TIM3, &tim);
    TIM_ITConfig(TIM3, TIM_IT_Update, ENABLE);
    TIM_Cmd(TIM3, ENABLE);

    nvic.NVIC_IRQChannel                   = TIM3_IRQn;
    nvic.NVIC_IRQChannelPreemptionPriority = 0x01;
    nvic.NVIC_IRQChannelSubPriority        = 0x03;
    nvic.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&nvic);
}

void TIM3_IRQHandler(void)
{
    if (TIM_GetITStatus(TIM3, TIM_IT_Update) == SET) {
        flag_100ms = 1;
        TIM_ClearITPendingBit(TIM3, TIM_IT_Update);
    }
}

/* ============================ EEPROM: 阈值与记录 ============================ */
void Load_Thresholds_From_EEPROM(void)
{
    uint8_t saved_t = AT24CXX_ReadOneByte(EE_TEMP_LIMIT);
    uint8_t saved_h = AT24CXX_ReadOneByte(EE_HUMI_LIMIT);

    if (saved_t > 0 && saved_t < 80) temp_limit = saved_t;
    else AT24CXX_WriteOneByte(EE_TEMP_LIMIT, temp_limit);

    if (saved_h > 0 && saved_h < 100) humi_limit = saved_h;
    else AT24CXX_WriteOneByte(EE_HUMI_LIMIT, humi_limit);

    if (AT24CXX_ReadOneByte(EE_LOG_INDEX) >= LOG_MAX ||
        AT24CXX_ReadOneByte(EE_LOG_COUNT) >  LOG_MAX) {     /* 首次使用: 清空记录 */
        AT24CXX_WriteOneByte(EE_LOG_INDEX, 0);
        AT24CXX_WriteOneByte(EE_LOG_COUNT, 0);
    }
}

void Save_Thresholds(void)
{
    AT24CXX_WriteOneByte(EE_TEMP_LIMIT, temp_limit);
    AT24CXX_WriteOneByte(EE_HUMI_LIMIT, humi_limit);
    printf("SAVE TL=%u HL=%u\r\n", temp_limit, humi_limit);
}

/* 报警开始时记录一条: 月 日 时 分 温度 湿度 (环形缓冲, 最多 8 条) */
void Log_Alarm_Event(void)
{
    uint8_t idx = AT24CXX_ReadOneByte(EE_LOG_INDEX);
    uint8_t cnt = AT24CXX_ReadOneByte(EE_LOG_COUNT);
    uint8_t rec[LOG_SIZE];
    uint8_t i;

    if (idx >= LOG_MAX) idx = 0;
    rec[0] = rtc_date.RTC_Month;
    rec[1] = rtc_date.RTC_Date;
    rec[2] = rtc_time.RTC_Hours;
    rec[3] = rtc_time.RTC_Minutes;
    rec[4] = temp_val;
    rec[5] = humi_val;
    for (i = 0; i < LOG_SIZE; i++) {
        AT24CXX_WriteOneByte(EE_LOG_BASE + idx * LOG_SIZE + i, rec[i]);
    }
    AT24CXX_WriteOneByte(EE_LOG_INDEX, (idx + 1) % LOG_MAX);
    if (cnt < LOG_MAX) AT24CXX_WriteOneByte(EE_LOG_COUNT, cnt + 1);
}

void Print_Alarm_Log(void)
{
    uint8_t idx = AT24CXX_ReadOneByte(EE_LOG_INDEX);
    uint8_t cnt = AT24CXX_ReadOneByte(EE_LOG_COUNT);
    uint8_t n, pos, base;

    if (cnt > LOG_MAX) cnt = 0;
    printf("ALARM LOG (%u records, oldest first)\r\n", cnt);
    for (n = 0; n < cnt; n++) {
        pos  = (uint8_t)((idx + LOG_MAX - cnt + n) % LOG_MAX);
        base = EE_LOG_BASE + pos * LOG_SIZE;
        printf("  #%u  %02u-%02u %02u:%02u  T=%uC H=%u%%\r\n", n + 1,
               AT24CXX_ReadOneByte(base + 0), AT24CXX_ReadOneByte(base + 1),
               AT24CXX_ReadOneByte(base + 2), AT24CXX_ReadOneByte(base + 3),
               AT24CXX_ReadOneByte(base + 4), AT24CXX_ReadOneByte(base + 5));
    }
}

/* ============================== LCD 显示 ============================== */
static void lcd_line(uint16_t y, const char *s)
{
    char buf[32];
    /* 补空格到固定宽度, 覆盖上一次留下的字符 */
    snprintf(buf, sizeof(buf), "%-26s", s);
    LCD_ShowString(10, y, 460, 24, 24, (u8 *)buf);
}

void Show_Static(void)
{
    LCD_Clear(WHITE);
    POINT_COLOR = BLUE;
    LCD_ShowString(10, 10, 400, 24, 24, (u8 *)"Env Monitor  STM32F407");
    LCD_ShowString(10, 40, 400, 16, 16, (u8 *)"KEY0:Mode KEY1:+ KEY2:- WK_UP:Mute");
}

void Show_Data(void)
{
    char s[40];
    static const char *mode_name[3] = {"NORMAL", "SET TEMP LIMIT", "SET HUMI LIMIT"};

    POINT_COLOR = BLACK;
    sprintf(s, "Date: 20%02u-%02u-%02u", rtc_date.RTC_Year, rtc_date.RTC_Month, rtc_date.RTC_Date);
    lcd_line(70, s);
    sprintf(s, "Time: %02u:%02u:%02u", rtc_time.RTC_Hours, rtc_time.RTC_Minutes, rtc_time.RTC_Seconds);
    lcd_line(100, s);

    if (dht_ok) sprintf(s, "Temp: %2u C   Humi: %2u %%", temp_val, humi_val);
    else        sprintf(s, "DHT11 ERROR");
    lcd_line(140, s);

    POINT_COLOR = (sys_mode == 1) ? RED : BLACK;
    sprintf(s, "Temp Limit: %2u C", temp_limit);
    lcd_line(170, s);
    POINT_COLOR = (sys_mode == 2) ? RED : BLACK;
    sprintf(s, "Humi Limit: %2u %%", humi_limit);
    lcd_line(200, s);

    POINT_COLOR = BLUE;
    sprintf(s, "Mode: %s", mode_name[sys_mode]);
    lcd_line(240, s);

    POINT_COLOR = alarm_on ? RED : GREEN;
    if (alarm_on) lcd_line(270, alarm_mute ? "STATUS: ALARM! (MUTE)" : "STATUS: ALARM!");
    else          lcd_line(270, "STATUS: NORMAL");
}

/* ============================== 按键处理 ============================== */
void Key_Handle(uint8_t key)
{
    switch (key) {
    case K_MODE:
        if (sys_mode != 0) Save_Thresholds();      /* 离开设置模式时保存 */
        sys_mode = (sys_mode + 1) % 3;
        printf("MODE %u\r\n", sys_mode);
        break;
    case K_UP:
        if (sys_mode == 1 && temp_limit < 79) temp_limit++;
        if (sys_mode == 2 && humi_limit < 99) humi_limit++;
        break;
    case K_DOWN:
        if (sys_mode == 1 && temp_limit > 1) temp_limit--;
        if (sys_mode == 2 && humi_limit > 1) humi_limit--;
        break;
    case K_MUTE:
        if (alarm_on) {
            alarm_mute = 1;
            BUZZER(0);
            printf("MUTE\r\n");
        }
        break;
    default:
        return;
    }
    Show_Data();
}

/* ============================== 串口命令 ==============================
 * 需要例程 usart.c 打开接收 (EN_USART1_RX = 1), 发送时以回车换行结尾:
 *   LOG            打印 EEPROM 中的报警记录
 *   CLR            清空报警记录
 *   TL=30          设置温度阈值      HL=75   设置湿度阈值
 *   TIME=14:30:00  设置 RTC 时间     DATE=26-12-09  设置日期
 */
#if EN_USART1_RX
static void Cmd_Handle(char *cmd)
{
    unsigned a, b, c;

    if (strcmp(cmd, "LOG") == 0) {
        Print_Alarm_Log();
    } else if (strcmp(cmd, "CLR") == 0) {
        AT24CXX_WriteOneByte(EE_LOG_INDEX, 0);
        AT24CXX_WriteOneByte(EE_LOG_COUNT, 0);
        printf("OK log cleared\r\n");
    } else if (sscanf(cmd, "TL=%u", &a) == 1 && a > 0 && a < 80) {
        temp_limit = (uint8_t)a;
        Save_Thresholds();
    } else if (sscanf(cmd, "HL=%u", &a) == 1 && a > 0 && a < 100) {
        humi_limit = (uint8_t)a;
        Save_Thresholds();
    } else if (sscanf(cmd, "TIME=%u:%u:%u", &a, &b, &c) == 3 && a < 24 && b < 60 && c < 60) {
        RTC_Set_Time((u8)a, (u8)b, (u8)c, RTC_H12_AM);
        printf("OK time %02u:%02u:%02u\r\n", a, b, c);
    } else if (sscanf(cmd, "DATE=%u-%u-%u", &a, &b, &c) == 3 && a < 100 && b >= 1 && b <= 12 && c >= 1 && c <= 31) {
        RTC_Set_Date((u8)a, (u8)b, (u8)c, 1);
        printf("OK date 20%02u-%02u-%02u\r\n", a, b, c);
    } else {
        printf("Unknown: %s (LOG, CLR, TL=, HL=, TIME=, DATE=)\r\n", cmd);
    }
}

static void Uart_Poll(void)
{
    char cmd[USART_REC_LEN];
    uint16_t len;

    if (USART_RX_STA & 0x8000) {                 /* 收到一行 (以 \r\n 结尾) */
        len = USART_RX_STA & 0x3FFF;
        if (len >= sizeof(cmd)) len = sizeof(cmd) - 1;
        memcpy(cmd, USART_RX_BUF, len);
        cmd[len] = '\0';
        USART_RX_STA = 0;
        Cmd_Handle(cmd);
    }
}
#else
static void Uart_Poll(void) { }
#endif

/* ============================== 报警判断 ============================== */
void Alarm_Check(void)
{
    uint8_t over = dht_ok && (temp_val > temp_limit || humi_val > humi_limit);

    if (over && !alarm_on) {                /* 进入报警 */
        alarm_on   = 1;
        alarm_mute = 0;
        Log_Alarm_Event();
        printf("ALARM START T=%u H=%u\r\n", temp_val, humi_val);
    } else if (!over && alarm_on) {         /* 解除报警 */
        alarm_on   = 0;
        alarm_mute = 0;
        BUZZER(0);
        ALARM_LED_OFF();
        printf("ALARM END\r\n");
    }
}

/* ================================ main ================================ */
int main(void)
{
    uint8_t key, t = 0, h = 0;
    uint8_t tick = 0;

    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
    BOARD_DELAY_INIT();
    BOARD_UART_INIT();
    LED_Init();
    BEEP_Init();
    KEY_Init();
    LCD_Init();
    printf("\r\n===== STM32F407 Env Monitor =====\r\n");

    while (My_RTC_Init()) {                         /* 0 = 成功 */
        printf("RTC init failed, retry\r\n");
        delay_ms(500);
    }

    AT24CXX_Init();
    if (AT24CXX_Check()) printf("AT24C02 not found\r\n");   /* 0 = 正常 */
    Load_Thresholds_From_EEPROM();

    if (DHT11_Init()) printf("DHT11 not found\r\n");        /* 0 = 正常 */

    TIM3_Int_Init(1000 - 1, 8400 - 1);              /* 84MHz/8400 = 10kHz, 计 1000 = 100ms */

    Show_Static();
    printf("TL=%u HL=%u\r\n", temp_limit, humi_limit);
    printf("date,time,temp,humi,temp_limit,humi_limit,status\r\n");

    while (1) {
        key = KEY_Scan(0);
        if (key) Key_Handle(key);
        Uart_Poll();

        if (flag_100ms) {
            flag_100ms = 0;
            tick++;

            /* 报警时: LED 每 200ms 翻转, 蜂鸣器 响 0.5s / 停 0.5s */
            if (alarm_on) {
                if (tick % 2 == 0) ALARM_LED_TOGGLE();
                BUZZER(!alarm_mute && (tick % 10) < 5);
            }

            if (tick >= 10) {                       /* 每 1 秒 */
                tick = 0;
                RUN_LED_TOGGLE();
                RTC_GetTime(RTC_Format_BIN, &rtc_time);
                RTC_GetDate(RTC_Format_BIN, &rtc_date);

                if (DHT11_Read_Data(&t, &h) == 0) {
                    temp_val = t;
                    humi_val = h;
                    dht_ok   = 1;
                } else {
                    dht_ok   = 0;
                }

                Alarm_Check();
                Show_Data();
                printf("20%02u-%02u-%02u,%02u:%02u:%02u,%u,%u,%u,%u,%s\r\n",
                       rtc_date.RTC_Year, rtc_date.RTC_Month, rtc_date.RTC_Date,
                       rtc_time.RTC_Hours, rtc_time.RTC_Minutes, rtc_time.RTC_Seconds,
                       temp_val, humi_val, temp_limit, humi_limit,
                       !dht_ok ? "DHT_ERR" : (alarm_on ? (alarm_mute ? "ALARM_MUTE" : "ALARM") : "OK"));
            }
        }
        delay_ms(10);
    }
}
