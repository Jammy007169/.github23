/**
 * @file    myiic.h
 * @brief   软件模拟 I2C 总线 (SCL=PB8, SDA=PB9)
 * @author  成员1
 */
#ifndef __MYIIC_H
#define __MYIIC_H

#include "stm32f4xx.h"

void    IIC_Init(void);
void    IIC_Start(void);
void    IIC_Stop(void);
uint8_t IIC_WaitAck(void);              /* 0 = 收到 ACK, 1 = 无应答 */
void    IIC_SendByte(uint8_t data);
uint8_t IIC_ReadByte(uint8_t ack);      /* ack=1 读完发 ACK, ack=0 发 NACK */

#endif
