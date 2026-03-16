#ifndef RTC_DRIVER_H
#define RTC_DRIVER_H

#include <stdint.h>
#include <stdbool.h>

/* Implementation: DS3231 over I2C2 (hi2c2). */

typedef struct
{
    uint16_t year;   // ör: 2026
    uint8_t  month;  // 1-12
    uint8_t  day;    // 1-31
    uint8_t  hour;   // 0-23
    uint8_t  minute; // 0-59
    uint8_t  second; // 0-59
    uint8_t  dow;    // 0-6 (Pazar=0, Pazartesi=1, ...)
} RtcTime;

/* Harici RTC'den zamanı oku. Başarılı ise true döner ve 't' doldurulur. */
bool rtc_get_time(RtcTime *t);

/* Harici RTC'nin zamanını ayarla. Başarılı ise true döner. */
bool rtc_set_time(const RtcTime *t);

#endif /* RTC_DRIVER_H */

