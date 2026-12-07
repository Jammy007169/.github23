/**
 * @file    usart.c
 * @brief   USART1 串口通信模块 (PA9=TX, PA10=RX, 8N1)
 * @author  成员3
 *
 * 接收: 使用 RXNE 中断逐字节接收，遇到回车/换行认为一行结束。
 * 发送: 重定向 printf，查询 TXE 标志发送。
 */
#include "usart.h"
#include <stdio.h>

static volatile char    s_rx_buf[USART_LINE_MAX];
static volatile uint8_t s_rx_len   = 0;
static volatile uint8_t s_line_ok  = 0;   /* 1 = 一行已接收完, 等待主循环取走 */

void USART1_Init(uint32_t baud)
{
    GPIO_InitTypeDef  gpio;
    USART_InitTypeDef usart;
    NVIC_InitTypeDef  nvic;

    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1, ENABLE);

    /* PA9/PA10 复用为 USART1 (AF7) */
    GPIO_PinAFConfig(GPIOA, GPIO_PinSource9,  GPIO_AF_USART1);
    GPIO_PinAFConfig(GPIOA, GPIO_PinSource10, GPIO_AF_USART1);
    gpio.GPIO_Pin   = GPIO_Pin_9 | GPIO_Pin_10;
    gpio.GPIO_Mode  = GPIO_Mode_AF;
    gpio.GPIO_OType = GPIO_OType_PP;
    gpio.GPIO_PuPd  = GPIO_PuPd_UP;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &gpio);

    usart.USART_BaudRate            = baud;
    usart.USART_WordLength          = USART_WordLength_8b;
    usart.USART_StopBits            = USART_StopBits_1;
    usart.USART_Parity              = USART_Parity_No;
    usart.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    usart.USART_Mode                = USART_Mode_Rx | USART_Mode_Tx;
    USART_Init(USART1, &usart);

    /* 接收中断 */
    USART_ITConfig(USART1, USART_IT_RXNE, ENABLE);
    nvic.NVIC_IRQChannel                   = USART1_IRQn;
    nvic.NVIC_IRQChannelPreemptionPriority = 1;
    nvic.NVIC_IRQChannelSubPriority        = 0;
    nvic.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&nvic);

    USART_Cmd(USART1, ENABLE);
}

void USART1_SendChar(char c)
{
    while (USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET);
    USART_SendData(USART1, (uint16_t)c);
}

/* USART1 中断服务函数: 接收一个字节 */
void USART1_IRQHandler(void)
{
    if (USART_GetITStatus(USART1, USART_IT_RXNE) != RESET) {
        char c = (char)USART_ReceiveData(USART1);   /* 读 DR 会清除 RXNE */

        if (s_line_ok) {
            return;                                  /* 上一行还没处理, 丢弃 */
        }
        if (c == '\r' || c == '\n') {
            if (s_rx_len > 0) {
                s_rx_buf[s_rx_len] = '\0';
                s_line_ok = 1;
            }
        } else if (s_rx_len < USART_LINE_MAX - 1) {
            s_rx_buf[s_rx_len++] = c;
        }
    }
    /* 溢出错误: 读 SR 再读 DR 清除 ORE */
    if (USART_GetFlagStatus(USART1, USART_FLAG_ORE) != RESET) {
        (void)USART_ReceiveData(USART1);
    }
}

uint8_t USART1_GetLine(char *buf, uint8_t size)
{
    uint8_t i;
    if (!s_line_ok || size == 0) {
        return 0;
    }
    for (i = 0; i < size - 1 && s_rx_buf[i] != '\0'; i++) {
        buf[i] = s_rx_buf[i];
    }
    buf[i]    = '\0';
    s_rx_len  = 0;
    s_line_ok = 0;            /* 允许接收下一行 */
    return 1;
}

/* ---------------- printf 重定向到 USART1 ---------------- */
#if defined(__GNUC__) && !defined(__ARMCC_VERSION)
/* GCC (newlib) */
int _write(int fd, char *ptr, int len)
{
    int i;
    (void)fd;
    for (i = 0; i < len; i++) {
        USART1_SendChar(ptr[i]);
    }
    return len;
}
#else
/* Keil MDK (ARMCC/ARMCLANG)，需勾选 "Use MicroLIB" */
int fputc(int ch, FILE *f)
{
    (void)f;
    USART1_SendChar((char)ch);
    return ch;
}
#endif
