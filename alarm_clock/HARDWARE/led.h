/**
 * @file    led.h
 * @brief   LED 与蜂鸣器 GPIO 模块
 * @author  成员2
 *
 * LED0 = PF9, LED1 = PF10 (低电平点亮)
 * BEEP = PF8              (高电平响)
 */
#ifndef __LED_H
#define __LED_H

#include "stm32f4xx.h"

#define LED_PORT     GPIOF
#define LED0_PIN     GPIO_Pin_9
#define LED1_PIN     GPIO_Pin_10
#define BEEP_PIN     GPIO_Pin_8

void LED_Init(void);
void LED0_Set(uint8_t on);
void LED1_Set(uint8_t on);
void LED0_Toggle(void);
void BEEP_Set(uint8_t on);

#endif
