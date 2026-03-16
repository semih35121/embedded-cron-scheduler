#include "app.h"

#include "stm32f4xx_hal.h"


#include "timeserver.h"

#include <stdio.h>
#include <stdarg.h>
/* ---- globals ---- */

extern UART_HandleTypeDef huart1;

SemaphoreHandle_t mtxUart = NULL;

void App_UartSend(const char* s, uint16_t len)
{
    xSemaphoreTake(mtxUart, portMAX_DELAY);
    HAL_UART_Transmit(&huart1, (uint8_t*)s, len, 50);
    xSemaphoreGive(mtxUart);
}

void App_Logf(const char* fmt, ...)
{
    char b[TX_MAX_LEN];
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(b, sizeof(b), fmt, ap);
    va_end(ap);
    if (n <= 0) return;
    if (n > (int)sizeof(b)) n = sizeof(b);
    App_UartSend(b, (uint16_t)n);
}

void App_Init(void)
{

    mtxUart = xSemaphoreCreateMutex();
    configASSERT( mtxUart);

    /* Cron / timeserver alt sistemi */
    timeserver_init();
    /* Burada timeserver_add_job ile cron job'larını ekleyebilirsin. */
    timeserver_task_create();


    App_Logf("[SYS] Ready.\r\n");
    App_Logf("CMD: READ | LED ON | LED OFF | STATUS | GPS STATUS | HOME RESET | DIST\r\n");
}

