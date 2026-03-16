#ifndef CRON_H
#define CRON_H

#include <stdint.h>
#include <stdbool.h>
#include "rtc_driver.h"

/* 5 alanlı cron:
 *  minute hour day-of-month month day-of-week
 *
 * Desteklenen özel formlar:
 *  - DOM: '?' (bu alanı dikkate alma), 'L' (ayın son günü)
 *  - DOW: '?' (bu alanı dikkate alma)
 * Diğer Quartz sembolleri (L-n, W, LW, xL, x#n, #, vs.) yok.
 */
typedef struct
{
    uint64_t minutes; /* bit 0-59 */
    uint32_t hours;   /* bit 0-23 */
    uint16_t months;  /* bit 1-12 */

    uint32_t dom_bits;   /* 1-31 (normal dom değerleri) */
    uint8_t  dow_bits;   /* 0-6 (normal dow değerleri) */

    bool dom_any;        /* DOM = '?' */
    bool dow_any;        /* DOW = '?' */
    bool dom_use_last;   /* DOM = 'L' (ayın son günü) */
} CronExpr;

/* Cron parser.
 * Destek:
 *  - Sayı, aralık, liste, step
 *  - Ay/Gün isimleri: JAN..DEC, SUN..SAT
 *  - DOM: '?', 'L', normal sayısal/liste/aralık/step
 *  - DOW: '?', normal sayısal/liste/aralık/step
 */
bool cron_parse(const char *expr_str, CronExpr *out);

/* Sadece sentaks kontrolü yapar, 5 alanlı cron dizgesi
 * geçerliyse true, aksi halde false döndürür.
 */
bool cron_is_valid(const char *expr_str);

/* Verilen zaman, cron ifadesiyle eşleşiyor mu? */
bool cron_match(const CronExpr *expr, const RtcTime *t);

/* Verilen bir başlangıç zamanından (from) sonra, cron ifadesine
 * uyan ilk zamanı (next) hesaplar. Bulunursa true döner.
 * Arama süre/future sınırı implementasyona bağlıdır.
 */
bool cron_next_run(const CronExpr *expr, const RtcTime *from, RtcTime *next);

#endif /* CRON_H */

