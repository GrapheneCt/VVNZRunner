# Venezia firmware application, clean: no media codecs and no media RPCs.
#
# Same as firmware_application_nosilk, but every media codec (AVC, M4V, video,
# AT9, MP3, AAC, CELP, SILK, NGS, AEC, JPEG) has been removed.  Every media RPC
# slot is present in main.c's table but points at a dummy returning RPC_NOT_FOUND;
# the non-media system RPCs (memory, VThreads, power, counters) stay functional.
#
# Consumes the static libraries produced by firmware_core (build/core).

GCC ?= mep-elf-
BINUTILS ?= mep-elf-
O ?= ../build/clean
CORE ?= ../build/core

CC := $(GCC)gcc
LD := $(BINUTILS)ld
OBJCOPY := $(BINUTILS)objcopy

CFLAGS := -mel -mivc2 -O2 -g -std=gnu99 -Wall -ffreestanding -fno-builtin -mtiny=0 \
	-I../firmware_core/include -I../firmware_core/kernel -I../firmware_core/drivers -Isrc
ASFLAGS := -mel -mivc2 -g -I../firmware_core/include -I../firmware_core/kernel -I../firmware_core/drivers -Isrc

# Recursive source discovery: every .c/.S under src/, at any depth.
rwildcard = $(foreach d,$(wildcard $1*),$(call rwildcard,$d/,$2)$(filter $(subst *,%,$2),$d))

application := $(sort $(call rwildcard,src/,*.c) $(call rwildcard,src/,*.S))
HEADERS := $(sort $(wildcard ../firmware_core/include/*.h ../firmware_core/kernel/*.h ../firmware_core/drivers/*.h) \
	$(call rwildcard,src/,*.h))

APP_OBJS := $(patsubst %,$(O)/%.o,$(basename $(application)))

LIBGCC ?= $(shell $(CC) -print-file-name=el/libgcc.a)

.PHONY: image clean
image: $(O)/vnzimg.bin

$(O)/vnzimg.elf: $(APP_OBJS) $(CORE)/libkernel.a $(CORE)/libdrivers.a $(CORE)/libutil.a image.ld
	$(LD) -T image.ld -Map $(O)/vnzimg.map -o $@ \
	    --whole-archive $(CORE)/libkernel.a $(CORE)/libdrivers.a --no-whole-archive \
	    $(APP_OBJS) \
	    --whole-archive $(CORE)/libutil.a --no-whole-archive \
	    $(LIBGCC)

$(O)/vnzimg.bin: $(O)/vnzimg.elf
	$(OBJCOPY) -O binary $< $@

$(O)/%.o: %.c $(HEADERS)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(O)/%.o: %.S $(HEADERS)
	@mkdir -p $(dir $@)
	$(CC) $(ASFLAGS) -c $< -o $@

clean:
	rm -rf $(O)
