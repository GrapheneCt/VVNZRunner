# HelloDraw sample firmware application (clean base: no media codecs), using
# PDCLib as its C standard library.
#
# PDCLib is vendored at src/pdclib (upstream sources) with a platform port in
# src/pdclib_platform (config, glue and stubs for this firmware); see
# pdclib_platform/Readme.txt.  PDCLib allocation uses a kernel pool heap the
# application creates with std_heap_create() (pdclib_platform/include/heap.h).
#
# Consumes the static libraries produced by firmware_core (build/core).

GCC ?= mep-elf-
BINUTILS ?= mep-elf-
O ?= ../build
CORE ?= ../build/core

CC := $(GCC)gcc
AR := $(BINUTILS)ar
LD := $(BINUTILS)ld
OBJCOPY := $(BINUTILS)objcopy

PDCLIB_DIR  := src/pdclib
PDCLIB_PORT := src/pdclib_platform

# The application sees the PDCLib headers first, so that <stdint.h>, <stdio.h>,
# <stdlib.h>, <string.h>, ... come from PDCLib rather than from firmware_core's
# minimal freestanding headers.
CFLAGS := -mel -mivc2 -O2 -g -std=gnu99 -Wall -ffreestanding -fno-builtin -mtiny=0 \
	-I$(PDCLIB_PORT)/include -I$(PDCLIB_DIR)/include \
	-I../firmware_core/include -I../firmware_core/kernel -I../firmware_core/drivers -Isrc
ASFLAGS := -mel -mivc2 -g -I$(PDCLIB_PORT)/include -I$(PDCLIB_DIR)/include \
	-I../firmware_core/include -I../firmware_core/kernel -I../firmware_core/drivers -Isrc

# PDCLib itself is built as the library: _PDCLIB_BUILD for its internals and
# _PDCLIB_STATIC_DEFINE to keep symbol visibility attributes out of the way.
# The kernel headers are on the path because the platform allocator uses the
# kernel heap API; PDCLib's own headers come first so
# <stdint.h>, <stdlib.h>, <string.h> ... still come from PDCLib.
PDCLIB_CFLAGS := -mel -mivc2 -O2 -g -std=gnu99 -Wall -ffreestanding -fno-builtin -mtiny=0 \
	-I$(PDCLIB_PORT)/include -I$(PDCLIB_DIR)/include \
	-I../firmware_core/include -I../firmware_core/kernel -I../firmware_core/drivers \
	-D_PDCLIB_BUILD -D_PDCLIB_STATIC_DEFINE

# Recursive source discovery: every .c/.S under src/, at any depth.
rwildcard = $(foreach d,$(wildcard $1*),$(call rwildcard,$d/,$2)$(filter $(subst *,%,$2),$d))

# Application sources (PDCLib and its platform port are built separately).
application := $(filter-out $(PDCLIB_DIR)/% $(PDCLIB_PORT)/%, \
	$(sort $(call rwildcard,src/,*.c) $(call rwildcard,src/,*.S)))

# PDCLib sources: the generic library minus dlmalloc (allocation is stubbed)
# and minus the POSIX-flavoured generic remove() (the port provides one).
pdclib_srcs := $(sort $(call rwildcard,$(PDCLIB_DIR)/functions/,*.c) \
	$(call rwildcard,$(PDCLIB_PORT)/functions/,*.c))
pdclib_srcs := $(filter-out \
	$(PDCLIB_DIR)/functions/_dlmalloc/malloc.c \
	$(PDCLIB_DIR)/functions/stdio/remove.c, \
	$(pdclib_srcs))

HEADERS := $(sort $(wildcard ../firmware_core/include/*.h ../firmware_core/kernel/*.h ../firmware_core/drivers/*.h) \
	$(call rwildcard,src/,*.h))

APP_OBJS := $(patsubst %,$(O)/%.o,$(basename $(application)))
PDCLIB_OBJS := $(patsubst %.c,$(O)/pdclib/%.o,$(pdclib_srcs))
PDCLIB_LIB := $(O)/libpdclib.a

LIBGCC ?= $(shell $(CC) -print-file-name=el/libgcc.a)

.PHONY: image clean
image: $(O)/vnzimg.bin

# firmware_core's libutil.a (string.c + softfloat.c) is deliberately NOT linked
# here: PDCLib provides the C string functions, and core's partial soft-float
# overlaps with libgcc's own float runtime (duplicate __adddf3 etc.).  libgcc
# supplies the float / 64-bit integer helpers for this image.
$(O)/vnzimg.elf: $(APP_OBJS) $(PDCLIB_LIB) $(CORE)/libkernel.a $(CORE)/libdrivers.a image.ld
	$(LD) -T image.ld -Map $(O)/vnzimg.map -o $@ \
	    --whole-archive $(CORE)/libkernel.a $(CORE)/libdrivers.a --no-whole-archive \
	    $(APP_OBJS) \
	    $(PDCLIB_LIB) \
	    "$(LIBGCC)"

$(O)/vnzimg.bin: $(O)/vnzimg.elf
	$(OBJCOPY) -O binary $< $@

$(PDCLIB_LIB): $(PDCLIB_OBJS)
	@mkdir -p $(dir $@)
	rm -f $@
	$(AR) rcs $@ $^

$(O)/pdclib/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(PDCLIB_CFLAGS) -c $< -o $@

$(O)/%.o: %.c $(HEADERS)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(O)/%.o: %.S $(HEADERS)
	@mkdir -p $(dir $@)
	$(CC) $(ASFLAGS) -c $< -o $@

clean:
	rm -rf $(O)
