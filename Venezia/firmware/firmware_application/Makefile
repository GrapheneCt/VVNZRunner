# Venezia firmware application: the user/codec code and the final image link.
#
# Consumes the static libraries produced by firmware_core:
#   $(CORE)/libkernel.a   -> .kernel region
#   $(CORE)/libdrivers.a  -> .unmanaged / .exception / .report regions
#   $(CORE)/libutil.a     -> .application region (linked after the app objects,
#                            matching the historic link order)
#
# Link order is significant: the image is byte-identical to the historic build
# only with kernel, drivers, application objects, libutil and silk in that
# order.  The archives are forced in with --whole-archive because drivers and
# vector/boot sections are unreferenced otherwise.

GCC ?= mep-elf-
BINUTILS ?= mep-elf-
O ?= ../build
CORE ?= ../build/core
SILK ?= contrib/silk-1.0.8

CC := $(GCC)gcc
LD := $(BINUTILS)ld
OBJCOPY := $(BINUTILS)objcopy

CFLAGS := -mel -mivc2 -O2 -g -std=gnu99 -Wall -ffreestanding -fno-builtin -mtiny=0 \
	-I../firmware_core/include -I../firmware_core/kernel -I../firmware_core/drivers -Isrc -I$(O)/silk/src
ASFLAGS := -mel -mivc2 -g -I../firmware_core/include -I../firmware_core/kernel -I../firmware_core/drivers -Isrc

# Recursive source discovery: every .c/.S under src/, at any depth.
rwildcard = $(foreach d,$(wildcard $1*),$(call rwildcard,$d/,$2)$(filter $(subst *,%,$2),$d))

application := $(filter-out src/silk/%,$(sort $(call rwildcard,src/,*.c) $(call rwildcard,src/,*.S)))
silk := $(sort $(notdir $(wildcard $(SILK)/src/*.c src/silk/*.c)))
silktree := $(O)/silk/src/.tree
HEADERS := $(sort $(wildcard ../firmware_core/include/*.h ../firmware_core/kernel/*.h ../firmware_core/drivers/*.h) $(call rwildcard,src/,*.h)) $(silktree)

APP_OBJS := $(patsubst %,$(O)/%.o,$(basename $(application)))
SILK_OBJS := $(patsubst %,$(O)/silk/%.o,$(basename $(silk)))

LIBGCC ?= $(shell $(CC) -print-file-name=el/libgcc.a)

.PHONY: image clean
image: $(O)/vnzimg.bin

$(O)/vnzimg.elf: $(APP_OBJS) $(SILK_OBJS) $(CORE)/libkernel.a $(CORE)/libdrivers.a $(CORE)/libutil.a image.ld
	$(LD) -T image.ld -Map $(O)/vnzimg.map -o $@ \
	    --whole-archive $(CORE)/libkernel.a $(CORE)/libdrivers.a --no-whole-archive \
	    $(APP_OBJS) \
	    --whole-archive $(CORE)/libutil.a --no-whole-archive \
	    $(SILK_OBJS) $(LIBGCC)

$(O)/vnzimg.bin: $(O)/vnzimg.elf
	$(OBJCOPY) -O binary $< $@

# The SILK tree: upstream sources plus Sony's overlay from src/silk.
$(silktree): $(wildcard $(SILK)/src/* $(SILK)/interface/*) $(wildcard src/silk/*)
	@rm -rf $(dir $@) && mkdir -p $(dir $@)
	cp $(SILK)/src/*.[ch] $(SILK)/interface/*.h $(dir $@)
	cp src/silk/*.[ch] $(dir $@)
	@touch $@

$(O)/%.o: %.c $(HEADERS)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(O)/%.o: %.S $(HEADERS)
	@mkdir -p $(dir $@)
	$(CC) $(ASFLAGS) -c $< -o $@

$(O)/silk/%.o: $(silktree) $(HEADERS)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $(O)/silk/src/$*.c -o $@

clean:
	rm -rf $(O)/src $(O)/silk $(O)/vnzimg.elf $(O)/vnzimg.bin $(O)/vnzimg.map
