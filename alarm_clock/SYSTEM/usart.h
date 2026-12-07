/**
 * @file    usart.h
 * @brief   USART1 串口通信模块 (PA9=TX, PA10=RX)
 * @author  成员3
 */
#ifndef __USART_H
#define __USART_H

#include "stm32f4xx.h"

#define USART_LINE_MAX  64

void    USART1_Init(uint32_t baud);
void    USART1_SendChar(char c);
uint8_t USART1_GetLine(char *buf, uint8_t size);   /* 收到完整一行返回 1 */

#endif
