/**
 * @file    at24c02.h
 * @brief   AT24C02 EEPROM 驱动 (256 字节, I2C 地址 0xA0) 与闹钟设置保存
 * @author  成员1
 */
#ifndef __AT24C02_H
#define __AT24C02_H

#include "stm32f4xx.h"
#include "rtc.h"

#define AT24_ADDR_W     0xA0
#define AT24_ADDR_R     0xA1

uint8_t AT24_ReadByte(uint8_t addr, uint8_t *data);   /* 0 = 成功 */
uint8_t AT24_WriteByte(uint8_t addr, uint8_t data);   /* 0 = 成功 */
uint8_t AT24_Check(void);                             /* 0 = 芯片正常 */

uint8_t AlarmCfg_Save(const AlarmCfg_t *cfg);         /* 0 = 成功 */
uint8_t AlarmCfg_Load(AlarmCfg_t *cfg);               /* 0 = 成功, 1 = 无有效数据 */

#endif
