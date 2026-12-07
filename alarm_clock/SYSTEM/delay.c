/**
 * @file    delay.c
 * @brief   SysTick 系统节拍与延时模块
 * @author  成员2
 *
 * SysTick 使用 HCLK(168MHz) 作为时钟，重装值 168000-1，每 1ms 产生一次中断。
 * delay_us 通过读取 SysTick->VAL 计数实现微秒级延时 (软件 I2C 使用)。
 */
#include "delay.h"

static volatile uint32_t s_ms_ticks = 0;

void Delay_Init(void)
{
    SysTick_Config(SystemCoreClock / 1000);   /* 1ms 中断, 优先级为最低 */
}

/* SysTick 中断服务函数: 毫秒计数 + 1 */
void SysTick_Handler(void)
{
    s_ms_ticks++;
}

uint32_t millis(void)
{
    return s_ms_ticks;
}

void delay_ms(uint32_t ms)
{
    uint32_t start = s_ms_ticks;
    while ((s_ms_ticks - start) < ms);        /* 无符号相减, 溢出也正确 */
}

void delay_us(uint32_t us)
{
    uint32_t ticks  = us * (SystemCoreClock / 1000000);
    uint32_t reload = SysTick->LOAD + 1;
    uint32_t told   = SysTick->VAL;
    uint32_t tnow, tcnt = 0;

    while (tcnt < ticks) {
        tnow = SysTick->VAL;
        if (tnow != told) {
            /* SysTick 是递减计数器 */
            tcnt += (tnow < told) ? (told - tnow) : (reload - tnow + told);
            told = tnow;
        }
    }
}
