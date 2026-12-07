/**
 * @file    command.c
 * @brief   串口命令解析模块
 * @author  成员3
 *
 * 支持的命令 (不区分大小写, 以回车结束):
 *   T=HH:MM:SS   设置当前时间 (也可以 T=HH:MM)
 *   A=HH:MM:SS   设置闹钟时间并开启闹钟 (也可以 A=HH:MM)
 *   ON / OFF     开启 / 关闭闹钟
 *   STOP         停止正在响的闹铃
 *   ?            显示当前状态
 *   HELP         显示帮助
 */
#include "command.h"
#include "rtc.h"
#include "at24c02.h"
#include "timer.h"
#include <stdio.h>

static char to_upper(char c)
{
    return (c >= 'a' && c <= 'z') ? (char)(c - 'a' + 'A') : c;
}

/* 比较命令字 (不区分大小写) */
static int cmd_equal(const char *s, const char *cmd)
{
    while (*cmd) {
        if (to_upper(*s) != *cmd) return 0;
        s++;
        cmd++;
    }
    return *s == '\0';
}

/* 读取两位数字 */
static int read_2digits(const char **p, uint8_t *val)
{
    const char *s = *p;
    if (s[0] < '0' || s[0] > '9' || s[1] < '0' || s[1] > '9') return 0;
    *val = (uint8_t)((s[0] - '0') * 10 + (s[1] - '0'));
    *p = s + 2;
    return 1;
}

/* 解析 "HH:MM" 或 "HH:MM:SS"，并检查范围。成功返回 1 */
static int parse_time(const char *s, uint8_t *h, uint8_t *m, uint8_t *sec)
{
    *sec = 0;
    if (!read_2digits(&s, h) || *s++ != ':' || !read_2digits(&s, m)) return 0;
    if (*s == ':') {
        s++;
        if (!read_2digits(&s, sec)) return 0;
    }
    if (*s != '\0') return 0;
    return (*h <= 23 && *m <= 59 && *sec <= 59);
}

static void print_status(void)
{
    uint8_t h, m, s;
    RTC_GetTimeHMS(&h, &m, &s);
    printf("Time %02u:%02u:%02u | Alarm %02u:%02u:%02u %s%s\r\n",
           h, m, s, g_alarm.hour, g_alarm.min, g_alarm.sec,
           g_alarm.enable ? "ON" : "OFF",
           Ring_IsActive() ? " | RINGING" : "");
}

static void save_alarm(void)
{
    Alarm_Apply();
    if (AlarmCfg_Save(&g_alarm) != 0) {
        printf("Warning: EEPROM write failed, setting not saved\r\n");
    }
}

void Cmd_PrintHelp(void)
{
    printf("Commands:\r\n");
    printf("  T=HH:MM:SS  set time\r\n");
    printf("  A=HH:MM:SS  set alarm (and turn it ON)\r\n");
    printf("  ON / OFF    alarm on / off\r\n");
    printf("  STOP        stop ringing\r\n");
    printf("  ?           show status\r\n");
}

void Cmd_Execute(const char *line)
{
    uint8_t h, m, s;
    char    c0 = to_upper(line[0]);

    if ((c0 == 'T' || c0 == 'A') && line[1] == '=') {
        if (!parse_time(line + 2, &h, &m, &s)) {
            printf("Error: format is %c=HH:MM:SS\r\n", c0);
            return;
        }
        if (c0 == 'T') {
            if (RTC_SetTimeHMS(h, m, s) == SUCCESS) {
                printf("OK time set to %02u:%02u:%02u\r\n", h, m, s);
            } else {
                printf("Error: RTC set time failed\r\n");
            }
        } else {
            g_alarm.hour   = h;
            g_alarm.min    = m;
            g_alarm.sec    = s;
            g_alarm.enable = 1;
            save_alarm();
            printf("OK alarm set to %02u:%02u:%02u ON\r\n", h, m, s);
        }
    } else if (cmd_equal(line, "ON")) {
        g_alarm.enable = 1;
        save_alarm();
        printf("OK alarm ON\r\n");
    } else if (cmd_equal(line, "OFF")) {
        g_alarm.enable = 0;
        Ring_Stop();
        save_alarm();
        printf("OK alarm OFF\r\n");
    } else if (cmd_equal(line, "STOP")) {
        Ring_Stop();
        printf("OK ringing stopped\r\n");
    } else if (cmd_equal(line, "?")) {
        print_status();
    } else if (cmd_equal(line, "HELP")) {
        Cmd_PrintHelp();
    } else {
        printf("Unknown command: %s (type HELP)\r\n", line);
    }
}
