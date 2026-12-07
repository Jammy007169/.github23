/**
 * @file    myiic.c
 * @brief   软件模拟 I2C 总线 (SCL=PB8, SDA=PB9)
 * @author  成员1
 *
 * 两根线都配置为开漏输出 + 上拉: 输出 1 时释放总线, 由上拉电阻拉高,
 * 开漏模式下仍可直接读取 IDR 得到 SDA 电平, 不需要切换输入/输出方向。
 * 标准模式 100kHz: 每个半周期约 5us。
 */
#include "myiic.h"
#include "delay.h"

#define IIC_PORT    GPIOB
#define IIC_SCL     GPIO_Pin_8
#define IIC_SDA     GPIO_Pin_9

#define SCL_H()     GPIO_SetBits(IIC_PORT, IIC_SCL)
#define SCL_L()     GPIO_ResetBits(IIC_PORT, IIC_SCL)
#define SDA_H()     GPIO_SetBits(IIC_PORT, IIC_SDA)
#define SDA_L()     GPIO_ResetBits(IIC_PORT, IIC_SDA)
#define SDA_READ()  GPIO_ReadInputDataBit(IIC_PORT, IIC_SDA)
#define IIC_DELAY() delay_us(5)

void IIC_Init(void)
{
    GPIO_InitTypeDef gpio;

    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB, ENABLE);
    gpio.GPIO_Pin   = IIC_SCL | IIC_SDA;
    gpio.GPIO_Mode  = GPIO_Mode_OUT;
    gpio.GPIO_OType = GPIO_OType_OD;     /* 开漏 */
    gpio.GPIO_PuPd  = GPIO_PuPd_UP;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(IIC_PORT, &gpio);

    SCL_H();
    SDA_H();                             /* 空闲状态: 两线均为高 */
}

/* 起始信号: SCL 为高时 SDA 由高变低 */
void IIC_Start(void)
{
    SDA_H();
    SCL_H();
    IIC_DELAY();
    SDA_L();
    IIC_DELAY();
    SCL_L();
}

/* 停止信号: SCL 为高时 SDA 由低变高 */
void IIC_Stop(void)
{
    SCL_L();
    SDA_L();
    IIC_DELAY();
    SCL_H();
    IIC_DELAY();
    SDA_H();
    IIC_DELAY();
}

/* 第 9 个时钟读取从机应答 */
uint8_t IIC_WaitAck(void)
{
    uint8_t timeout = 0;

    SDA_H();                             /* 释放 SDA, 由从机拉低 */
    IIC_DELAY();
    SCL_H();
    IIC_DELAY();
    while (SDA_READ() == Bit_SET) {
        if (++timeout > 250) {
            IIC_Stop();
            return 1;                    /* 无应答 */
        }
    }
    SCL_L();
    return 0;
}

static void iic_send_ack(uint8_t ack)
{
    SCL_L();
    if (ack) SDA_L(); else SDA_H();
    IIC_DELAY();
    SCL_H();
    IIC_DELAY();
    SCL_L();
}

/* 发送一个字节, 高位在前; SCL 为低时改变 SDA, SCL 为高时从机采样 */
void IIC_SendByte(uint8_t data)
{
    uint8_t i;
    SCL_L();
    for (i = 0; i < 8; i++) {
        if (data & 0x80) SDA_H(); else SDA_L();
        data <<= 1;
        IIC_DELAY();
        SCL_H();
        IIC_DELAY();
        SCL_L();
    }
}

uint8_t IIC_ReadByte(uint8_t ack)
{
    uint8_t i, data = 0;
    SDA_H();                             /* 释放 SDA, 由从机驱动 */
    for (i = 0; i < 8; i++) {
        SCL_L();
        IIC_DELAY();
        SCL_H();
        data <<= 1;
        if (SDA_READ() == Bit_SET) data |= 0x01;
        IIC_DELAY();
    }
    iic_send_ack(ack);
    return data;
}
