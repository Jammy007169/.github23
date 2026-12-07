/**
 * @file    key.c
 * @brief   按键外部中断 (EXTI) 模块
 * @author  成员3
 *
 * 每个按键连接一条 EXTI 线 (PA0->EXTI0, PE2->EXTI2, PE3->EXTI3, PE4->EXTI4)。
 * 中断中不做延时: 用 millis() 记录时间实现消抖, 把事件放入环形队列,
 * 由主循环取出处理, 保证中断服务函数尽量短。
 */
#include "key.h"
#include "delay.h"

#define KEY_QUEUE_SIZE  8

static volatile uint8_t  s_queue[KEY_QUEUE_SIZE];
static volatile uint8_t  s_head = 0, s_tail = 0;
static volatile uint32_t s_last_ms[5] = {0};

/* 配置一条按键 EXTI 线 */
static void key_exti_config(uint32_t line, EXTITrigger_TypeDef trig, uint8_t irq)
{
    EXTI_InitTypeDef exti;
    NVIC_InitTypeDef nvic;

    exti.EXTI_Line    = line;
    exti.EXTI_Mode    = EXTI_Mode_Interrupt;
    exti.EXTI_Trigger = trig;
    exti.EXTI_LineCmd = ENABLE;
    EXTI_Init(&exti);

    nvic.NVIC_IRQChannel                   = irq;
    nvic.NVIC_IRQChannelPreemptionPriority = 2;   /* 所有按键同一优先级, 互不嵌套 */
    nvic.NVIC_IRQChannelSubPriority        = 0;
    nvic.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&nvic);
}

void KEY_Init(void)
{
    GPIO_InitTypeDef gpio;

    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA | RCC_AHB1Periph_GPIOE, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_SYSCFG, ENABLE);

    /* KEY0/1/2: 输入, 上拉 */
    gpio.GPIO_Pin   = GPIO_Pin_2 | GPIO_Pin_3 | GPIO_Pin_4;
    gpio.GPIO_Mode  = GPIO_Mode_IN;
    gpio.GPIO_PuPd  = GPIO_PuPd_UP;
    gpio.GPIO_Speed = GPIO_Speed_2MHz;
    GPIO_Init(GPIOE, &gpio);

    /* WK_UP: 输入, 下拉 */
    gpio.GPIO_Pin  = GPIO_Pin_0;
    gpio.GPIO_PuPd = GPIO_PuPd_DOWN;
    GPIO_Init(GPIOA, &gpio);

    /* GPIO 引脚连接到 EXTI 线 */
    SYSCFG_EXTILineConfig(EXTI_PortSourceGPIOA, EXTI_PinSource0);
    SYSCFG_EXTILineConfig(EXTI_PortSourceGPIOE, EXTI_PinSource2);
    SYSCFG_EXTILineConfig(EXTI_PortSourceGPIOE, EXTI_PinSource3);
    SYSCFG_EXTILineConfig(EXTI_PortSourceGPIOE, EXTI_PinSource4);

    key_exti_config(EXTI_Line0, EXTI_Trigger_Rising,  EXTI0_IRQn);   /* WK_UP 高有效 */
    key_exti_config(EXTI_Line2, EXTI_Trigger_Falling, EXTI2_IRQn);
    key_exti_config(EXTI_Line3, EXTI_Trigger_Falling, EXTI3_IRQn);
    key_exti_config(EXTI_Line4, EXTI_Trigger_Falling, EXTI4_IRQn);
}

/* 消抖后把按键事件放入队列 (仅在中断中调用) */
static void key_push(uint8_t key)
{
    uint32_t now = millis();
    uint8_t  next;

    if ((now - s_last_ms[key]) < KEY_DEBOUNCE_MS) {
        return;                         /* 距离上次触发太近, 视为抖动 */
    }
    s_last_ms[key] = now;

    next = (uint8_t)((s_head + 1) % KEY_QUEUE_SIZE);
    if (next != s_tail) {               /* 队列未满 */
        s_queue[s_head] = key;
        s_head = next;
    }
}

uint8_t Key_GetEvent(void)
{
    uint8_t key;
    if (s_head == s_tail) {
        return KEY_NONE;
    }
    key    = s_queue[s_tail];
    s_tail = (uint8_t)((s_tail + 1) % KEY_QUEUE_SIZE);
    return key;
}

/* ---------------- EXTI 中断服务函数 ---------------- */
void EXTI0_IRQHandler(void)
{
    if (EXTI_GetITStatus(EXTI_Line0) != RESET) {
        if (GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_0) == Bit_SET) key_push(WKUP_PRES);
        EXTI_ClearITPendingBit(EXTI_Line0);
    }
}

void EXTI2_IRQHandler(void)
{
    if (EXTI_GetITStatus(EXTI_Line2) != RESET) {
        if (GPIO_ReadInputDataBit(GPIOE, GPIO_Pin_2) == Bit_RESET) key_push(KEY2_PRES);
        EXTI_ClearITPendingBit(EXTI_Line2);
    }
}

void EXTI3_IRQHandler(void)
{
    if (EXTI_GetITStatus(EXTI_Line3) != RESET) {
        if (GPIO_ReadInputDataBit(GPIOE, GPIO_Pin_3) == Bit_RESET) key_push(KEY1_PRES);
        EXTI_ClearITPendingBit(EXTI_Line3);
    }
}

void EXTI4_IRQHandler(void)
{
    if (EXTI_GetITStatus(EXTI_Line4) != RESET) {
        if (GPIO_ReadInputDataBit(GPIOE, GPIO_Pin_4) == Bit_RESET) key_push(KEY0_PRES);
        EXTI_ClearITPendingBit(EXTI_Line4);
    }
}
