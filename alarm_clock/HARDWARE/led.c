/**
 * @file    led.c
 * @brief   LED 与蜂鸣器 GPIO 模块
 * @author  成员2
 */
#include "led.h"

#if LED_ACTIVE_LOW
  #define LED_LEVEL(on)  ((on) ? Bit_RESET : Bit_SET)
#else
  #define LED_LEVEL(on)  ((on) ? Bit_SET : Bit_RESET)
#endif

static void gpio_out(GPIO_TypeDef *port, uint16_t pin)
{
    GPIO_InitTypeDef gpio;

    gpio.GPIO_Pin   = pin;
    gpio.GPIO_Mode  = GPIO_Mode_OUT;      /* 通用输出 */
    gpio.GPIO_OType = GPIO_OType_PP;      /* 推挽 */
    gpio.GPIO_PuPd  = GPIO_PuPd_NOPULL;
    gpio.GPIO_Speed = GPIO_Speed_2MHz;    /* LED/蜂鸣器不需要高速 */
    GPIO_Init(port, &gpio);
}

void LED_Init(void)
{
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA | RCC_AHB1Periph_GPIOB |
                           RCC_AHB1Periph_GPIOF, ENABLE);

    gpio_out(LED0_PORT, LED0_PIN);
    gpio_out(LED1_PORT, LED1_PIN);
    gpio_out(BEEP_PORT, BEEP_PIN);

    LED0_Set(0);
    LED1_Set(0);
    BEEP_Set(0);
}

void LED0_Set(uint8_t on)
{
    GPIO_WriteBit(LED0_PORT, LED0_PIN, LED_LEVEL(on));
}

void LED1_Set(uint8_t on)
{
    GPIO_WriteBit(LED1_PORT, LED1_PIN, LED_LEVEL(on));
}

void LED0_Toggle(void)
{
    GPIO_ToggleBits(LED0_PORT, LED0_PIN);
}

void BEEP_Set(uint8_t on)
{
    GPIO_WriteBit(BEEP_PORT, BEEP_PIN, on ? Bit_SET : Bit_RESET);   /* 高电平响 */
}
