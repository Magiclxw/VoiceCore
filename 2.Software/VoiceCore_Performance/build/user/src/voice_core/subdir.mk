################################################################################
# Automatically-generated file. Do not edit!
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../user/src/voice_core/analog_device.c \
../user/src/voice_core/user_ch9329.c \
../user/src/voice_core/user_led.c \
../user/src/voice_core/voice_core.c \
../user/src/voice_core/data_manager.c \
../user/src/voice_core/hid_protocol.c

OBJS += \
./user/src/voice_core/analog_device.o \
./user/src/voice_core/user_ch9329.o \
./user/src/voice_core/user_led.o \
./user/src/voice_core/voice_core.o \
./user/src/voice_core/data_manager.o \
./user/src/voice_core/hid_protocol.o


C_DEPS += \
./user/src/voice_core/analog_device.d \
./user/src/voice_core/user_ch9329.d \
./user/src/voice_core/user_led.d \
./user/src/voice_core/voice_core.d \
./user/src/voice_core/data_manager.d \
./user/src/voice_core/hid_protocol.d

# Each subdirectory must supply rules for building sources it contributes
user/src/voice_core/%.o: ../user/src/voice_core/%.c
	@echo 'Building file: $<'
	@$(CROSS_COMPILE)gcc $(CCFLAGS) -MF"$(@:%.o=%.d)" -MT"$(@:%.o=%.d) $(@:%.o=%.o)" -o "$@" "$<"
	