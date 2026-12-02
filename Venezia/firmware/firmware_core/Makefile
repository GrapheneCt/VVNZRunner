# Venezia firmware core: kernel, drivers and the freestanding runtime pieces.
#
# Builds three static libraries consumed by firmware_application:
#   $(O)/libkernel.a   kernel objects
#   $(O)/libdrivers.a  driver objects (unmanaged, report, exception, entry)
#   $(O)/libutil.a     lib/string.c, lib/softfloat.c
#
# Object order matters: GNU make's $(wildcard) returns files in directory
# creation order, and the final image is byte-identical to the historic build
# only if the objects are linked in the same order.  Do not reorder the files.

GCC ?= mep-elf-
BINUTILS ?= mep-elf-
O ?= ../build/core

CC := $(GCC)gcc
AR := $(BINUTILS)ar

CFLAGS := -mel -mivc2 -O2 -g -std=gnu99 -Wall -ffreestanding -fno-builtin -mtiny=0 \
	-Iinclude -Ikernel -Idrivers
ASFLAGS := -mel -mivc2 -g -Iinclude -Ikernel -Idrivers

kernel := $(wildcard kernel/*.c kernel/*.S)
drivers := $(wildcard drivers/*.c drivers/*.S)
lib := $(wildcard lib/*.c)
HEADERS := $(wildcard include/*.h kernel/*.h drivers/*.h)

objs = $(patsubst %,$(O)/%.o,$(basename $($(1))))

KERNEL_OBJS := $(call objs,kernel)
$(KERNEL_OBJS): CFLAGS += -ml
DRIVER_OBJS := $(call objs,drivers)
LIB_OBJS := $(call objs,lib)

.PHONY: all clean
all: $(O)/libkernel.a $(O)/libdrivers.a $(O)/libutil.a

$(O)/libkernel.a: $(KERNEL_OBJS)
	@mkdir -p $(dir $@)
	rm -f $@
	$(AR) rcs $@ $^

$(O)/libdrivers.a: $(DRIVER_OBJS)
	@mkdir -p $(dir $@)
	rm -f $@
	$(AR) rcs $@ $^

$(O)/libutil.a: $(LIB_OBJS)
	@mkdir -p $(dir $@)
	rm -f $@
	$(AR) rcs $@ $^

$(O)/%.o: %.c $(HEADERS)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(O)/%.o: %.S $(HEADERS)
	@mkdir -p $(dir $@)
	$(CC) $(ASFLAGS) -c $< -o $@

clean:
	rm -rf $(O)
