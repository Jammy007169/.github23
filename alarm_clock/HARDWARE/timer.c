/**
 * @file    timer.c
 * @brief   TIM3 定时器模块: 100ms 节拍, 负责 LED 闪烁和闹铃响声节奏
 * @author  成员2
 *
 * TIM3 挂在 APB1 上。APB1 分频系数不为 1 时，定时器时钟 = PCLK1 x 2 = 84MHz。
 * 预分频 PSC = 84MHz / 10kHz - 1 = 8399  -> 计数频率 10kHz
 * 自动重装 ARR = 1000 - 1                -> 每 100ms 溢出一次
 */
#include "timer.h"
#include "led.h"

#define TICK_MS          100
#define RING_PERIOD      10     /* 响声节奏周期: 10 个节拍 = 1 秒 */

static volatile uint8_t  s_ringing    = 0;
static volatile uint16_t s_ring_ticks = 0;
static volatile uint8_t  s_led_div    = 0;

/* 每秒的响声节奏: "嘀-嘀-嘀------" */
static const uint8_t s_ring_pattern[RING_PERIOD] = {1, 0, 1, 0, 1, 0, 0, 0, 0, 0};

void TIM3_Init(void)
{
    TIM_TimeBaseInitTypeDef tim;
    NVIC_InitTypeDef        nvic;
    RCC_ClocksTypeDef       clk;
    uint32_t                tim_clk;

    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3, ENABLE);

    /* 根据实际 PCLK1 计算定时器时钟 */
    RCC_GetClocksFreq(&clk);
    tim_clk = (clk.HCLK_Frequency == clk.PCLK1_Frequency)
              ? clk.PCLK1_Frequency : clk.PCLK1_Frequency * 2;

    tim.TIM_Prescaler         = (uint16_t)(tim_clk / 10000 - 1);   /* 10kHz */
    tim.TIM_Period            = 10 * TICK_MS - 1;                  /* 100ms */
    tim.TIM_CounterMode       = TIM_CounterMode_Up;
    tim.TIM_ClockDivision     = TIM_CKD_DIV1;
    tim.TIM_RepetitionCounter = 0;
    TIM_TimeBaseInit(TIM3, &tim);

    TIM_ClearITPendingBit(TIM3, TIM_IT_Update);
    TIM_ITConfig(TIM3, TIM_IT_Update, ENABLE);

    nvic.NVIC_IRQChannel                   = TIM3_IRQn;
    nvic.NVIC_IRQChannelPreemptionPriority = 3;
    nvic.NVIC_IRQChannelSubPriority        = 0;
    nvic.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&nvic);

    TIM_Cmd(TIM3, ENABLE);
}

void Ring_Start(void)
{
    s_ring_ticks = 0;
    s_ringing    = 1;
}

void Ring_Stop(void)
{
    s_ringing = 0;
    BEEP_Set(0);
}

uint8_t Ring_IsActive(void)
{
    return s_ringing;
}

/* TIM3 中断服务函数: 每 100ms 执行一次 */
void TIM3_IRQHandler(void)
{
    if (TIM_GetITStatus(TIM3, TIM_IT_Update) != RESET) {
        TIM_ClearITPendingBit(TIM3, TIM_IT_Update);

        if (s_ringing) {
            /* 闹铃中: 蜂鸣器按节奏响, LED0 快速闪烁 */
            BEEP_Set(s_ring_pattern[s_ring_ticks % RING_PERIOD]);
            LED0_Toggle();
            if (++s_ring_ticks >= RING_TIMEOUT_S * (1000 / TICK_MS)) {
                Ring_Stop();
            }
        } else {
            /* 正常运行: LED0 每 500ms 翻转一次 (心跳灯) */
            if (++s_led_div >= 5) {
                s_led_div = 0;
                LED0_Toggle();
            }
        }
    }
}
