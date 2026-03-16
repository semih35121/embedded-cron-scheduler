################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (9-2020-q2-update)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../App/Src/app.c \
../App/Src/app_alarm.c \
../App/Src/app_cmd.c \
../App/Src/app_gps_task.c \
../App/Src/app_led.c \
../App/Src/app_uart_cmd.c \
../App/Src/app_uart_gps.c \
../App/Src/cron.c \
../App/Src/geo.c \
../App/Src/ltr329.c \
../App/Src/neo6m.c \
../App/Src/rtc_driver.c \
../App/Src/timeserver.c 

OBJS += \
./App/Src/app.o \
./App/Src/app_alarm.o \
./App/Src/app_cmd.o \
./App/Src/app_gps_task.o \
./App/Src/app_led.o \
./App/Src/app_uart_cmd.o \
./App/Src/app_uart_gps.o \
./App/Src/cron.o \
./App/Src/geo.o \
./App/Src/ltr329.o \
./App/Src/neo6m.o \
./App/Src/rtc_driver.o \
./App/Src/timeserver.o 

C_DEPS += \
./App/Src/app.d \
./App/Src/app_alarm.d \
./App/Src/app_cmd.d \
./App/Src/app_gps_task.d \
./App/Src/app_led.d \
./App/Src/app_uart_cmd.d \
./App/Src/app_uart_gps.d \
./App/Src/cron.d \
./App/Src/geo.d \
./App/Src/ltr329.d \
./App/Src/neo6m.d \
./App/Src/rtc_driver.d \
./App/Src/timeserver.d 


# Each subdirectory must supply rules for building sources it contributes
App/Src/%.o: ../App/Src/%.c App/Src/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m4 -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32F446xx -c -I../Core/Inc -I"D:/RTOS-Workspaces/F446RTOS/ThirdParty/FreeRtos" -I"D:/RTOS-Workspaces/F446RTOS/ThirdParty/FreeRtos/include" -I"D:/RTOS-Workspaces/F446RTOS/ThirdParty/FreeRtos/portable/GCC/ARM_CM4F" -I../Drivers/STM32F4xx_HAL_Driver/Inc -I../Drivers/STM32F4xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32F4xx/Include -I../Drivers/CMSIS/Include -I"D:/RTOS-Workspaces/F446RTOS/App/Inc" -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb -o "$@"

