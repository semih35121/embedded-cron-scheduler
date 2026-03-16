/**
 * @file   rtc_driver.c
 * @brief  DS3231 RTC driver over I2C2 (HI2C2).
 *         Ensure hi2c2 and MX_I2C2_Init() are defined (e.g. in main.c)
 *         and HAL_I2C_MspInit handles I2C2 (e.g. PB10=SCL, PB11=SDA, AF4).
 */

#include "rtc_driver.h"
#include "stm32f4xx_hal.h"

/* I2C2 handle: define in main.c and init with MX_I2C2_Init() */
extern I2C_HandleTypeDef hi2c2;

/* DS3231 7-bit I2C address */
#define DS3231_ADDR        (0x68U << 1)

/* Time/date register base (seconds = 0x00) */
#define DS3231_REG_SEC     0x00
#define DS3231_REG_MIN     0x01
#define DS3231_REG_HOUR    0x02
#define DS3231_REG_DOW     0x03  /* 1-7, 1=Sunday */
#define DS3231_REG_DATE    0x04
#define DS3231_REG_MONTH   0x05
#define DS3231_REG_YEAR    0x06

#define DS3231_TIME_LEN    7

static uint8_t bcd2bin(uint8_t b)
{
    return (uint8_t)(((b >> 4) * 10) + (b & 0x0FU));
}

static uint8_t bin2bcd(uint8_t v)
{
    return (uint8_t)(((v / 10U) << 4) | (v % 10U));
}

bool rtc_get_time(RtcTime *t)
{
    if (t == NULL)
        return false;

    uint8_t buf[DS3231_TIME_LEN];
    HAL_StatusTypeDef st = HAL_I2C_Mem_Read(&hi2c2, DS3231_ADDR, DS3231_REG_SEC,
                                           I2C_MEMADD_SIZE_8BIT,
                                           buf, DS3231_TIME_LEN, 100);
    if (st != HAL_OK)
        return false;

    t->second = bcd2bin(buf[0] & 0x7FU);
    t->minute = bcd2bin(buf[1] & 0x7FU);
    /* Hour: bit6 = 0 for 24h mode */
    t->hour   = bcd2bin(buf[2] & 0x3FU);
    /* Day of week: DS3231 1=Sunday -> RtcTime 0=Sunday */
    uint8_t dow_reg = bcd2bin(buf[3] & 0x07U);
    t->dow    = (dow_reg >= 1 && dow_reg <= 7) ? (uint8_t)(dow_reg - 1) : 0;
    t->day    = bcd2bin(buf[4] & 0x3FU);
    t->month  = bcd2bin(buf[5] & 0x1FU);
    t->year   = (uint16_t)(2000 + bcd2bin(buf[6]));

    /* Sanity bounds */
    if (t->second > 59) t->second = 59;
    if (t->minute > 59) t->minute = 59;
    if (t->hour   > 23) t->hour   = 23;
    if (t->dow    >  6) t->dow    = 0;
    if (t->day    <  1) t->day    = 1;
    if (t->day    > 31) t->day    = 31;
    if (t->month  <  1) t->month  = 1;
    if (t->month  > 12) t->month  = 12;

    return true;
}

bool rtc_set_time(const RtcTime *src)
{
    if (src == NULL)
        return false;

    RtcTime t = *src;

    /* Basit sınırlandırmalar */
    if (t.second > 59) t.second = 0;
    if (t.minute > 59) t.minute = 0;
    if (t.hour   > 23) t.hour   = 0;
    if (t.day    <  1) t.day    = 1;
    if (t.day    > 31) t.day    = 31;
    if (t.month  <  1) t.month  = 1;
    if (t.month  > 12) t.month  = 12;

    /* Yıl: DS3231 0-99, 2000 tabanlı kabul edelim */
    uint16_t year = t.year;
    if (year < 2000U)
        year = 2000U;
    uint8_t year2 = (uint8_t)(year - 2000U);

    /* DOW: RtcTime 0-6 (Pazar=0) -> DS3231 1-7 (Pazar=1) */
    uint8_t dow_reg = (uint8_t)((t.dow % 7U) + 1U);

    uint8_t buf[DS3231_TIME_LEN];
    buf[0] = bin2bcd(t.second & 0x7FU);
    buf[1] = bin2bcd(t.minute & 0x7FU);
    /* 24 saat modu, bit6=0 */
    buf[2] = bin2bcd(t.hour & 0x3FU);
    buf[3] = bin2bcd(dow_reg & 0x07U);
    buf[4] = bin2bcd(t.day & 0x3FU);
    /* Month: century bit (bit7) kullanılmıyor, 0 bırakıyoruz */
    buf[5] = bin2bcd(t.month & 0x1FU);
    buf[6] = bin2bcd(year2);

    HAL_StatusTypeDef st = HAL_I2C_Mem_Write(&hi2c2, DS3231_ADDR, DS3231_REG_SEC,
                                             I2C_MEMADD_SIZE_8BIT,
                                             buf, DS3231_TIME_LEN, 100);
    return (st == HAL_OK);
}
