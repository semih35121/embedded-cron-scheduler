#include "cron.h"
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

static int days_in_month(int year, int month)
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

static int parse_month_name(const char *s)
{
    static const char *names[] =
    {
        "JAN","FEB","MAR","APR","MAY","JUN",
        "JUL","AUG","SEP","OCT","NOV","DEC"
    };
    char buf[4] = {0};
    int len = 0;
    while (*s && len < 3)
    {
        buf[len++] = (char)toupper((unsigned char)*s++);
    }
    buf[len] = '\0';
    for (int i = 0; i < 12; ++i)
    {
        if (strcmp(buf, names[i]) == 0)
            return i + 1;
    }
    return -1;
}

static int parse_dow_name(const char *s)
{
    static const char *names[] =
    {
        "SUN","MON","TUE","WED","THU","FRI","SAT"
    };
    char buf[4] = {0};
    int len = 0;
    while (*s && len < 3)
    {
        buf[len++] = (char)toupper((unsigned char)*s++);
    }
    buf[len] = '\0';
    for (int i = 0; i < 7; ++i)
    {
        if (strcmp(buf, names[i]) == 0)
            return i;
    }
    return -1;
}

static void set_range64(uint64_t *bm, int from, int to, int step)
{
    for (int v = from; v <= to; v += step)
    {
        if (v >= 0 && v < 64)
        {
            *bm |= ((uint64_t)1ULL << v);
        }
    }
}

static void set_range32(uint32_t *bm, int from, int to, int step)
{
    for (int v = from; v <= to; v += step)
    {
        if (v >= 0 && v < 32)
        {
            *bm |= ((uint32_t)1UL << v);
        }
    }
}

static void set_range16(uint16_t *bm, int from, int to, int step)
{
    for (int v = from; v <= to; v += step)
    {
        if (v >= 0 && v < 16)
        {
            *bm |= ((uint16_t)1U << v);
        }
    }
}

static void set_range8(uint8_t *bm, int from, int to, int step)
{
    for (int v = from; v <= to; v += step)
    {
        if (v >= 0 && v < 8)
        {
            *bm |= ((uint8_t)1U << v);
        }
    }
}

static bool parse_numeric_field64(const char *field, int min, int max, uint64_t *bm)
{
    *bm = 0;
    char local[64];
    strncpy(local, field, sizeof(local) - 1);
    local[sizeof(local) - 1] = '\0';

    char *saveptr = NULL;
    char *seg = strtok_r(local, ",", &saveptr);
    bool any = false;

    while (seg)
    {
        char *slash = strchr(seg, '/');
        int step = 1;
        if (slash)
        {
            *slash = '\0';
            step = atoi(slash + 1);
            if (step <= 0) return false;
        }

        if (strcmp(seg, "*") == 0)
        {
            set_range64(bm, min, max, step);
            any = true;
        }
        else
        {
            char *dash = strchr(seg, '-');
            int from, to;
            if (dash)
            {
                *dash = '\0';
                from = atoi(seg);
                to   = atoi(dash + 1);
            }
            else
            {
                from = to = atoi(seg);
            }
            if (from < min || to > max || from > to)
                return false;
            set_range64(bm, from, to, step);
            any = true;
        }

        seg = strtok_r(NULL, ",", &saveptr);
    }

    return any;
}

static bool parse_numeric_field32(const char *field, int min, int max, uint32_t *bm)
{
    uint64_t tmp;
    if (!parse_numeric_field64(field, min, max, &tmp))
        return false;
    *bm = (uint32_t)tmp;
    return true;
}

static bool parse_numeric_field16(const char *field, int min, int max, uint16_t *bm)
{
    uint64_t tmp;
    if (!parse_numeric_field64(field, min, max, &tmp))
        return false;
    *bm = (uint16_t)tmp;
    return true;
}

static bool parse_month_field(const char *field, uint16_t *months)
{
    *months = 0;

    if (strcmp(field, "*") == 0)
    {
        set_range16(months, 1, 12, 1);
        return true;
    }

    char local[64];
    strncpy(local, field, sizeof(local) - 1);
    local[sizeof(local) - 1] = '\0';

    char *saveptr = NULL;
    char *seg = strtok_r(local, ",", &saveptr);
    bool any = false;

    while (seg)
    {
        char *slash = strchr(seg, '/');
        int step = 1;
        if (slash)
        {
            *slash = '\0';
            step = atoi(slash + 1);
            if (step <= 0) return false;
        }

        if (strncmp(seg, "*",1) == 0)
        {
            set_range16(months, 1, 12, step);
            any = true;
        }
        else
        {
            char *dash = strchr(seg, '-');
            int from, to;
            if (dash)
            {
                *dash = '\0';
                const char *a = seg;
                const char *b = dash + 1;

                int ma = parse_month_name(a);
                int mb = parse_month_name(b);

                if (ma < 0) ma = atoi(a);
                if (mb < 0) mb = atoi(b);

                from = ma;
                to   = mb;
            }
            else
            {
                int m = parse_month_name(seg);
                if (m < 0) m = atoi(seg);
                from = to = m;
            }

            if (from < 1 || to > 12 || from > to)
                return false;

            set_range16(months, from, to, step);
            any = true;
        }

        seg = strtok_r(NULL, ",", &saveptr);
    }

    return any;
}

static bool parse_dow_bits(const char *field, uint8_t *dow_bits)
{
    *dow_bits = 0;

    if (strcmp(field, "*") == 0)
    {
        set_range8(dow_bits, 0, 6, 1);
        return true;
    }

    char local[64];
    strncpy(local, field, sizeof(local) - 1);
    local[sizeof(local) - 1] = '\0';

    char *saveptr = NULL;
    char *seg = strtok_r(local, ",", &saveptr);
    bool any = false;

    while (seg)
    {
        char *slash = strchr(seg, '/');
        int step = 1;
        if (slash)
        {
            *slash = '\0';
            step = atoi(slash + 1);
            if (step <= 0) return false;
        }

        if (strncmp(seg, "*",1) == 0)
        {
            set_range8(dow_bits, 0, 6, step);
            any = true;
        }
        else
        {
            char *dash = strchr(seg, '-');
            int from, to;
            if (dash)
            {
                *dash = '\0';
                const char *a = seg;
                const char *b = dash + 1;

                int da = parse_dow_name(a);
                int db = parse_dow_name(b);
                if (da < 0) da = atoi(a);
                if (db < 0) db = atoi(b);

                from = da;
                to   = db;
            }
            else
            {
                int d = parse_dow_name(seg);
                if (d < 0) d = atoi(seg);
                from = to = d;
            }

            if (from < 0 || to > 6 || from > to)
                return false;

            set_range8(dow_bits, from, to, step);
            any = true;
        }

        seg = strtok_r(NULL, ",", &saveptr);
    }

    return any;
}

static bool parse_dom_field(const char *field, CronExpr *out)
{
    out->dom_any      = false;
    out->dom_use_last = false;
    out->dom_bits     = 0;

    if (strcmp(field, "?") == 0)
    {
        out->dom_any = true;
        set_range32(&out->dom_bits, 1, 31, 1);
        return true;
    }

    if (strcmp(field, "L") == 0)
    {
        out->dom_use_last = true;
        return true;
    }

    return parse_numeric_field32(field, 1, 31, &out->dom_bits);
}

static bool parse_dow_field(const char *field, CronExpr *out)
{
    out->dow_any  = false;
    out->dow_bits = 0;

    if (strcmp(field, "?") == 0)
    {
        out->dow_any = true;
        set_range8(&out->dow_bits, 0, 6, 1);
        return true;
    }

    return parse_dow_bits(field, &out->dow_bits);
}

bool cron_parse(const char *expr_str, CronExpr *out)
{
    if (!expr_str || !out)
        return false;

    memset(out, 0, sizeof(*out));

    char buf[96];
    strncpy(buf, expr_str, sizeof(buf) - 1);
    buf[sizeof(buf) - 1] = '\0';

    char *tokens[5] = {0};
    int count = 0;

    char *saveptr = NULL;
    char *tok = strtok_r(buf, " \t", &saveptr);
    while (tok && count < 5)
    {
        tokens[count++] = tok;
        tok = strtok_r(NULL, " \t", &saveptr);
    }
    if (count != 5)
        return false;

    if (!parse_numeric_field64(tokens[0], 0, 59, &out->minutes)) return false;
    if (!parse_numeric_field32(tokens[1], 0, 23, &out->hours))   return false;
    if (!parse_dom_field(tokens[2], out))                        return false;
    if (!parse_month_field(tokens[3], &out->months))             return false;
    if (!parse_dow_field(tokens[4], out))                        return false;

    return true;
}

static bool match_dom(const CronExpr *e, const RtcTime *t)
{
    int dim = days_in_month(t->year, t->month);

    if (e->dom_any)
    {
        return true;
    }

    if (e->dom_use_last)
    {
        int target = dim;
        return (t->day == target);
    }

    return (e->dom_bits & ((uint32_t)1UL << t->day)) != 0;
}

static bool match_dow(const CronExpr *e, const RtcTime *t)
{
    if (e->dow_any)
    {
        return true;
    }

    return (e->dow_bits & ((uint8_t)1U << t->dow)) != 0;
}

bool cron_match(const CronExpr *expr, const RtcTime *t)
{
    if (!expr || !t)
        return false;

    if (!(expr->minutes & ((uint64_t)1ULL << t->minute))) return false;
    if (!(expr->hours   & ((uint32_t)1UL << t->hour)))    return false;
    if (!(expr->months  & ((uint16_t)1U  << t->month)))   return false;

    bool dom_ok = match_dom(expr, t);
    bool dow_ok = match_dow(expr, t);

    if (expr->dom_any && !expr->dow_any)
    {
        return dow_ok;
    }
    else if (!expr->dom_any && expr->dow_any)
    {
        return dom_ok;
    }
    else if (!expr->dom_any && !expr->dow_any)
    {
        return dom_ok || dow_ok;
    }
    else
    {
        return true;
    }
}

bool cron_is_valid(const char *expr_str)
{
    CronExpr tmp;
    return cron_parse(expr_str, &tmp);
}

bool cron_next_run(const CronExpr *expr, const RtcTime *from, RtcTime *next)
{
    if (!expr || !from || !next)
        return false;

    /* Dakika dakika tarayan basit algoritmaya geri döndük. */
    const int max_steps = 366 * 24 * 60; /* 1 yıl civarı pencere. */

    RtcTime cur = *from;

    /* from anından SONRAKİ dakikadan itibaren tara. */
    for (int i = 0; i < max_steps; ++i)
    {
        /* Bir dakika ilerlet. */
        cur.minute++;
        if (cur.minute > 59)
        {
            cur.minute = 0;
            cur.hour++;
            if (cur.hour > 23)
            {
                cur.hour = 0;
                cur.day++;

                /* Haftanın gününü de bir gün ilerlet. */
                cur.dow = (uint8_t)((cur.dow + 1U) % 7U);

                int dim = days_in_month(cur.year, cur.month);
                if (cur.day > dim)
                {
                    cur.day = 1;
                    cur.month++;
                    if (cur.month > 12)
                    {
                        cur.month = 1;
                        cur.year++;
                    }
                }
            }
        }

        if (cron_match(expr, &cur))
        {
            *next = cur;
            return true;
        }
    }

    return false;
}

