################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (9-2020-q2-update)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../ThirdParty/FreeRtos/portable/GCC/ARM_CM4_MPU/mpu_wrappers_v2_asm.c \
../ThirdParty/FreeRtos/portable/GCC/ARM_CM4_MPU/port.c 

OBJS += \
./ThirdParty/FreeRtos/portable/GCC/ARM_CM4_MPU/mpu_wrappers_v2_asm.o \
./ThirdParty/FreeRtos/portable/GCC/ARM_CM4_MPU/port.o 

C_DEPS += \
./ThirdParty/FreeRtos/portable/GCC/ARM_CM4_MPU/mpu_wrappers_v2_asm.d \
./ThirdParty/FreeRtos/portable/GCC/ARM_CM4_MPU/port.d 


# Each subdirectory must supply rules for building sources it contributes
ThirdParty/FreeRtos/portable/GCC/ARM_CM4_MPU/%.o: ../ThirdParty/FreeRtos/portable/GCC/ARM_CM4_MPU/%.c ThirdParty/FreeRtos/portable/GCC/ARM_CM4_MPU/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m4 -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32F446xx -c -I../Core/Inc -I"D:/RTOS-Workspaces/F446RTOS/ThirdParty/FreeRtos" -I"D:/RTOS-Workspaces/F446RTOS/ThirdParty/FreeRtos/include" -I"D:/RTOS-Workspaces/F446RTOS/ThirdParty/FreeRtos/portable/GCC/ARM_CM4F" -I../Drivers/STM32F4xx_HAL_Driver/Inc -I../Drivers/STM32F4xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32F4xx/Include -I../Drivers/CMSIS/Include -I"D:/RTOS-Workspaces/F446RTOS/App/Inc" -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb -o "$@"

