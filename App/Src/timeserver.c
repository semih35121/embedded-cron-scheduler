#include "timeserver.h"
#include "FreeRTOS.h"
#include "task.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <limits.h>

static CronJob    *s_head          = NULL;
static TaskHandle_t s_cronTaskHandle = NULL;

/* ---- Yardımcı zaman fonksiyonları (next_run için) ---- */

static int days_in_month_simple(int year, int month)
{
    static const int dpm[12] = { 31,28,31,30,31,30,31,31,30,31,30,31 };
    int dim = dpm[month - 1];
    if (month == 2)
    {
        bool leap = ((year % 4 == 0 && year % 100 != 0) || (year % 400 == 0));
        if (leap) dim = 29;
    }
    return dim;
}

static int64_t rtc_to_epoch_seconds(const RtcTime *t)
{
    int64_t days = 0;

    for (int y = 2000; y < (int)t->year; ++y)
    {
        days += 365;
        bool leap = ((y % 4 == 0 && y % 100 != 0) || (y % 400 == 0));
        if (leap) days += 1;
    }

    for (int m = 1; m < (int)t->month; ++m)
    {
        days += days_in_month_simple(t->year, m);
    }

    days += (int64_t)(t->day - 1);

    int64_t secs = days * 24 * 3600;
    secs += (int64_t)t->hour   * 3600;
    secs += (int64_t)t->minute * 60;
    secs += (int64_t)t->second;
    return secs;
}

static int32_t diff_seconds(const RtcTime *a, const RtcTime *b)
{
    int64_t ea = rtc_to_epoch_seconds(a);
    int64_t eb = rtc_to_epoch_seconds(b);
    int64_t diff = eb - ea;
    if (diff > INT32_MAX) diff = INT32_MAX;
    if (diff < INT32_MIN) diff = INT32_MIN;
    return (int32_t)diff;
}

static bool parse_yymmddhhmmss(const char *s, RtcTime *out)
{
    if (!s || !out || strlen(s) < 12)
        return false;

    int yy, MM, dd, hh, mm, ss;
    if (sscanf(s, "%2d%2d%2d%2d%2d%2d", &yy, &MM, &dd, &hh, &mm, &ss) != 6)
        return false;

    out->year   = (uint16_t)(2000 + yy);
    out->month  = (uint8_t)MM;
    out->day    = (uint8_t)dd;
    out->hour   = (uint8_t)hh;
    out->minute = (uint8_t)mm;
    out->second = (uint8_t)ss;
    out->dow    = 0;
    return true;
}

/* Her job için bir sonraki çalışacağı zamanı hesaplar. */
static void update_job_next_run(CronJob *job, const RtcTime *from_opt)
{
    if (!job)
        return;

    RtcTime base;
    if (from_opt)
    {
        base = *from_opt;
    }
    else
    {
        if (!rtc_get_time(&base))
        {
            job->next_run[0] = '\0';
            return;
        }
    }

    RtcTime nr;
    if (cron_next_run(&job->expr, &base, &nr))
    {
        unsigned yy = (unsigned)(nr.year % 100U);
        (void)snprintf(job->next_run, sizeof(job->next_run),
                       "%02u%02u%02u%02u%02u%02u",
                       yy,
                       (unsigned)nr.month,
                       (unsigned)nr.day,
                       (unsigned)nr.hour,
                       (unsigned)nr.minute,
                       (unsigned)nr.second);
    }
    else
    {
        job->next_run[0] = '\0';
    }
}

static void CronTask(void *arg)
{
    (void)arg;

    for (;;)
    {
        /* Job'ları next_run'a göre sırala ve en erken job'u bul. */
        timeserver_sort_by_next_run();

        CronJob *job = s_head;
        TickType_t delay_ticks = pdMS_TO_TICKS(1000); /* varsayılan 1 sn */

        if (job && job->next_run[0] != '\0')
        {
            RtcTime now;
            if (rtc_get_time(&now))
            {
                RtcTime nr;
                if (parse_yymmddhhmmss(job->next_run, &nr))
                {
                    int32_t diff = diff_seconds(&now, &nr);
                    if (diff <= 0)
                    {
                        delay_ticks = 0;
                    }
                    else
                    {
                        uint32_t ms = (uint32_t)diff * 1000U;
                        /* Çok uzak beklemeleri sınırlamak istersen (ör. 1 saat). */
                        if (ms > 3600000U)
                        {
                            ms = 3600000U;
                        }
                        delay_ticks = pdMS_TO_TICKS(ms);
                    }
                }
            }
        }

        /* Yeni job eklendiyse notification ile erken uyandırılabilir. */
        (void)xTaskNotifyGive(pdTRUE, delay_ticks);

        /* Uykudan sonra zamanı kontrol et. */
        timeserver_tick();
    }
}

void timeserver_init(void)
{
    CronJob *cur = s_head;
    while (cur)
    {
        CronJob *n = cur->next;
        free(cur);
        cur = n;
    }
    s_head = NULL;
}

CronJob* timeserver_add_job(const char *cron_str, CronCallback cb, void *user_data)
{
    if (!cron_str || !cb)
        return NULL;

    CronExpr expr;
    if (!cron_parse(cron_str, &expr))
        return NULL;

    CronJob *job = (CronJob*)malloc(sizeof(CronJob));
    if (!job)
        return NULL;

    job->expr = expr;
    job->cb   = cb;
    job->user_data = user_data;

    job->last_run_year   = -1;
    job->last_run_month  = -1;
    job->last_run_day    = -1;
    job->last_run_hour   = -1;
    job->last_run_minute = -1;

    job->next = s_head;
    s_head    = job;

    /* Oluşturulduğunda bir sonraki çalışma zamanını hesapla. */
    update_job_next_run(job, NULL);

    /* Cron task'i varsa, bekleme süresini yeniden hesaplaması için uyandır. */
    if (s_cronTaskHandle)
    {
        xTaskNotifyGive(s_cronTaskHandle);
    }

    return job;
}

void timeserver_remove_job(CronJob *job)
{
    if (!job || !s_head)
        return;

    if (s_head == job)
    {
        s_head = job->next;
        free(job);
        return;
    }

    CronJob *prev = s_head;
    CronJob *cur  = s_head->next;

    while (cur)
    {
        if (cur == job)
        {
            prev->next = cur->next;
            free(cur);
            return;
        }
        prev = cur;
        cur  = cur->next;
    }
}

void timeserver_tick(void)
{
    RtcTime now;
    if (!rtc_get_time(&now))
        return;

    CronJob *cur = s_head;
    while (cur)
    {
        if (cron_match(&cur->expr, &now))
        {
            if (!(cur->last_run_year   == (int)now.year   &&
                  cur->last_run_month  == (int)now.month  &&
                  cur->last_run_day    == (int)now.day    &&
                  cur->last_run_hour   == (int)now.hour   &&
                  cur->last_run_minute == (int)now.minute))
            {
                cur->last_run_year   = now.year;
                cur->last_run_month  = now.month;
                cur->last_run_day    = now.day;
                cur->last_run_hour   = now.hour;
                cur->last_run_minute = now.minute;

                cur->cb(cur->user_data);
                /* Çalıştıktan sonra bir sonraki zamanı güncelle. */
                update_job_next_run(cur, &now);
            }
        }
        cur = cur->next;
    }
}

void timeserver_sort_by_next_run(void)
{
    RtcTime now;
    bool have_now = rtc_get_time(&now);

    /* Önce next_run boş olan job'lar için güncelleme dene. */
    CronJob *cur = s_head;
    while (cur)
    {
        if (cur->next_run[0] == '\0' && have_now)
        {
            update_job_next_run(cur, &now);
        }
        cur = cur->next;
    }

    /* Basit eklemeli sıralama ile bağlı listeyi yeniden sırala. */
    CronJob *sorted = NULL;
    cur = s_head;
    while (cur)
    {
        CronJob *next = cur->next;
        cur->next = NULL;

        /* Karşılaştırma: boş next_run en sona gider.
         * YYMMDDHHMMSS formatı leksik olarak kronolojik sıralıdır.
         */
        if (!sorted)
        {
            sorted = cur;
        }
        else
        {
            CronJob *prev = NULL;
            CronJob *it   = sorted;
            while (it)
            {
                int cmp;
                if (cur->next_run[0] == '\0')
                {
                    cmp = 1;
                }
                else if (it->next_run[0] == '\0')
                {
                    cmp = -1;
                }
                else
                {
                    cmp = strcmp(cur->next_run, it->next_run);
                }

                if (cmp < 0)
                {
                    break;
                }

                prev = it;
                it   = it->next;
            }

            if (!prev)
            {
                cur->next = sorted;
                sorted    = cur;
            }
            else
            {
                cur->next = it;
                prev->next = cur;
            }
        }

        cur = next;
    }

    s_head = sorted;
}

void timeserver_task_create(void)
{
    const UBaseType_t prio = tskIDLE_PRIORITY + 1;
    const uint16_t    stk  = 384;

    xTaskCreate(CronTask, "Cron_Task", stk, NULL, prio, &s_cronTaskHandle);
}

