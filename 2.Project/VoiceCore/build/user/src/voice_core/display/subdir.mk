C_SRCS += \
../user/src/voice_core/display/icons.c \
../user/src/voice_core/display/ui.c \
../user/src/voice_core/display/emot.c

OBJS += \
./user/src/voice_core/display/icons.o \
./user/src/voice_core/display/ui.o \
./user/src/voice_core/display/emot.o

C_DEPS += \
./user/src/voice_core/display/icons.d \
./user/src/voice_core/display/ui.d \
./user/src/voice_core/display/emot.d

# Each subdirectory must supply rules for building sources it contributes
user/src/voice_core/display/%.o: ../suser/src/voice_core/display/%.c
	@echo 'Building file: $<'
	@$(CROSS_COMPILE)gcc $(CCFLAGS) -MF"$(@:%.o=%.d)" -MT"$(@:%.o=%.d) $(@:%.o=%.o)" -o "$@" "$<"


