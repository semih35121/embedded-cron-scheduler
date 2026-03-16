#include <stdint.h>
#include <stdbool.h>
#include "stm32f4xx_hal.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"
#include "event_groups.h"

/* ---- RTOS objects ---- */



extern SemaphoreHandle_t mtxUart;


void App_Init(void);
void App_UartSend(const char* s, uint16_t len);
void App_Logf(const char* fmt, ...);

