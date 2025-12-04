# Makefile for STM32 BluePill with libopencm3

PREFIX		?= arm-none-eabi
CC		= $(PREFIX)-gcc
LD		= $(PREFIX)-gcc
OBJCOPY		= $(PREFIX)-objcopy
SIZE		= $(PREFIX)-size

DEVICE		= stm32f103c8
OPENCM3_DIR	= ../libopencm3
PROJECT		= blinky_timer
CFILES		= main_libopencm3.c

INCLUDES	+= -I$(OPENCM3_DIR)/include
LIBDIR		= $(OPENCM3_DIR)/lib
LDFLAGS		+= -L$(LIBDIR)
LDLIBS		+= -lopencm3_stm32f1
LDFLAGS		+= --static -nostartfiles
LDFLAGS		+= -T$(OPENCM3_DIR)/lib/stm32/f1/stm32f103c8t6.ld

CFLAGS		+= -Os -ggdb3
CFLAGS		+= -Wextra -Wshadow -Wimplicit-function-declaration
CFLAGS		+= -Wredundant-decls -Wmissing-prototypes -Wstrict-prototypes
CFLAGS		+= -fno-common -ffunction-sections -fdata-sections
CFLAGS		+= -mcpu=cortex-m3 -mthumb -msoft-float
CFLAGS		+= -DSTM32F1

OBJS = $(CFILES:.c=.o)

all: $(PROJECT).bin $(PROJECT).hex

$(PROJECT).elf: $(OBJS)
	$(LD) $(LDFLAGS) $^ $(LDLIBS) -o $@
	$(SIZE) $@

%.bin: %.elf
	$(OBJCOPY) -O binary $< $@

%.hex: %.elf
	$(OBJCOPY) -O ihex $< $@

%.o: %.c
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

clean:
	rm -f *.o *.elf *.bin *.hex

flash: $(PROJECT).bin
	openocd -f interface/stlink-v2.cfg -f target/stm32f1x.cfg \
		-c "program $(PROJECT).bin verify reset exit 0x08000000"

.PHONY: all clean flash