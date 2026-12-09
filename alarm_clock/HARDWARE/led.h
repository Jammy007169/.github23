/**
 * @file    led.h
 * @brief   LED 与蜂鸣器 GPIO 模块
 * @author  成员2
 *
 * 实验箱 STM32F407_VER1.2 核心板 (丝印读取):
 *   LED0 = 板上 LED1 = PB6   (低电平点亮, 若不亮则把 LED_ACTIVE_LOW 改为 0)
 *   LED1 = 板上 LED2 = PA4
 *   BEEP = PF8               (引脚待确认, 见接线表)
 */
#ifndef __LED_H
#define __LED_H

#include "stm32f4xx.h"

#define LED_ACTIVE_LOW  1            /* 1: 低电平点亮; 0: 高电平点亮 */

#define LED0_PORT    GPIOB
#define LED0_PIN     GPIO_Pin_6
#define LED1_PORT    GPIOA
#define LED1_PIN     GPIO_Pin_4
#define BEEP_PORT    GPIOF
#define BEEP_PIN     GPIO_Pin_8

void LED_Init(void);
void LED0_Set(uint8_t on);
void LED1_Set(uint8_t on);
void LED0_Toggle(void);
void BEEP_Set(uint8_t on);

#endif
