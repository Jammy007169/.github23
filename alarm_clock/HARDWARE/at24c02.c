/**
 * @file    at24c02.c
 * @brief   AT24C02 EEPROM 驱动 (256 字节, I2C 地址 0xA0) 与闹钟设置保存
 * @author  成员1
 *
 * 闹钟设置在 EEPROM 中的存储格式 (地址 0x00 ~ 0x05):
 *   0x00: 标志 0xA5 (表示数据有效)
 *   0x01: 时   0x02: 分   0x03: 秒   0x04: 开关
 *   0x05: 校验和 = 前 5 个字节之和的低 8 位
 * 断电后闹钟设置不会丢失。
 */
#include "at24c02.h"
#include "myiic.h"
#include "delay.h"

#define CFG_BASE        0x00
#define CFG_MAGIC       0xA5
#define CFG_LEN         6
#define CHECK_ADDR      0xFF           /* 自检使用最后一个字节 */
#define CHECK_VALUE     0x55

uint8_t AT24_ReadByte(uint8_t addr, uint8_t *data)
{
    IIC_Start();
    IIC_SendByte(AT24_ADDR_W);          /* 先写入要读的地址 (伪写) */
    if (IIC_WaitAck()) return 1;
    IIC_SendByte(addr);
    if (IIC_WaitAck()) return 1;

    IIC_Start();                        /* 重复起始, 进入读模式 */
    IIC_SendByte(AT24_ADDR_R);
    if (IIC_WaitAck()) return 1;
    *data = IIC_ReadByte(0);            /* 只读一个字节, 回 NACK */
    IIC_Stop();
    return 0;
}

uint8_t AT24_WriteByte(uint8_t addr, uint8_t data)
{
    IIC_Start();
    IIC_SendByte(AT24_ADDR_W);
    if (IIC_WaitAck()) return 1;
    IIC_SendByte(addr);
    if (IIC_WaitAck()) return 1;
    IIC_SendByte(data);
    if (IIC_WaitAck()) return 1;
    IIC_Stop();
    delay_ms(5);                        /* 等待芯片内部写周期 (最长 5ms) */
    return 0;
}

uint8_t AT24_Check(void)
{
    uint8_t v = 0;
    if (AT24_ReadByte(CHECK_ADDR, &v)) return 1;
    if (v == CHECK_VALUE) return 0;

    /* 第一次使用: 写入测试值再读回 */
    if (AT24_WriteByte(CHECK_ADDR, CHECK_VALUE)) return 1;
    if (AT24_ReadByte(CHECK_ADDR, &v)) return 1;
    return (v == CHECK_VALUE) ? 0 : 1;
}

uint8_t AlarmCfg_Save(const AlarmCfg_t *cfg)
{
    uint8_t buf[CFG_LEN];
    uint8_t i;

    buf[0] = CFG_MAGIC;
    buf[1] = cfg->hour;
    buf[2] = cfg->min;
    buf[3] = cfg->sec;
    buf[4] = cfg->enable;
    buf[5] = (uint8_t)(buf[0] + buf[1] + buf[2] + buf[3] + buf[4]);

    for (i = 0; i < CFG_LEN; i++) {
        if (AT24_WriteByte(CFG_BASE + i, buf[i])) return 1;
    }
    return 0;
}

uint8_t AlarmCfg_Load(AlarmCfg_t *cfg)
{
    uint8_t buf[CFG_LEN];
    uint8_t i;

    for (i = 0; i < CFG_LEN; i++) {
        if (AT24_ReadByte(CFG_BASE + i, &buf[i])) return 1;
    }
    if (buf[0] != CFG_MAGIC) return 1;
    if (buf[5] != (uint8_t)(buf[0] + buf[1] + buf[2] + buf[3] + buf[4])) return 1;
    if (buf[1] > 23 || buf[2] > 59 || buf[3] > 59 || buf[4] > 1) return 1;

    cfg->hour   = buf[1];
    cfg->min    = buf[2];
    cfg->sec    = buf[3];
    cfg->enable = buf[4];
    return 0;
}
