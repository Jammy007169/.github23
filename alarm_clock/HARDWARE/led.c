/**
 * @file    led.c
 * @brief   LED 与蜂鸣器 GPIO 模块
 * @author  成员2
 */
#include "led.h"

void LED_Init(void)
{
    GPIO_InitTypeDef gpio;

    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOF, ENABLE);

    gpio.GPIO_Pin   = LED0_PIN | LED1_PIN | BEEP_PIN;
    gpio.GPIO_Mode  = GPIO_Mode_OUT;      /* 通用输出 */
    gpio.GPIO_OType = GPIO_OType_PP;      /* 推挽 */
    gpio.GPIO_PuPd  = GPIO_PuPd_NOPULL;
    gpio.GPIO_Speed = GPIO_Speed_2MHz;    /* LED/蜂鸣器不需要高速 */
    GPIO_Init(LED_PORT, &gpio);

    LED0_Set(0);
    LED1_Set(0);
    BEEP_Set(0);
}

void LED0_Set(uint8_t on)
{
    if (on) GPIO_ResetBits(LED_PORT, LED0_PIN);   /* 低电平亮 */
    else    GPIO_SetBits(LED_PORT, LED0_PIN);
}

void LED1_Set(uint8_t on)
{
    if (on) GPIO_ResetBits(LED_PORT, LED1_PIN);
    else    GPIO_SetBits(LED_PORT, LED1_PIN);
}

void LED0_Toggle(void)
{
    GPIO_ToggleBits(LED_PORT, LED0_PIN);
}

void BEEP_Set(uint8_t on)
{
    if (on) GPIO_SetBits(LED_PORT, BEEP_PIN);     /* 高电平响 */
    else    GPIO_ResetBits(LED_PORT, BEEP_PIN);
}
