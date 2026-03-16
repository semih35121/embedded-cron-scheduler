#ifndef TIMESERVER_H
#define TIMESERVER_H

#include <stdbool.h>
#include "cron.h"
#include "rtc_driver.h"

typedef void (*CronCallback)(void *user_data);

typedef struct CronJob
{
    CronExpr     expr;
    CronCallback cb;
    void        *user_data;

    int last_run_year;
    int last_run_month;
    int last_run_day;
    int last_run_hour;
    int last_run_minute;

    /* Bu job'un bir sonraki çalışacağı zaman (YYMMDDHHMMSS) */
    char next_run[13];

    struct CronJob *next;
} CronJob;

void      timeserver_init(void);
CronJob*  timeserver_add_job(const char *cron_str, CronCallback cb, void *user_data);
void      timeserver_remove_job(CronJob *job);
void      timeserver_tick(void);

/* Tüm job'lar için next_run alanını güncelleyip,
 * en yakın tarihten en uzağa göre listeyi sıralar.
 */
void      timeserver_sort_by_next_run(void);

/* CronTask oluşturur ve zamanlamayı next_run + cron_next_run
 * algoritmasına göre yönetir.
 */
void      timeserver_task_create(void);

#endif /* TIMESERVER_H */

