CC      ?= gcc
CFLAGS  ?= -std=c11 -Wall -Wextra -Werror -O2
BUILD   ?= build

.PHONY: all test clean usb-distro

all: $(BUILD)/partitioner $(BUILD)/formatter $(BUILD)/distro-installer

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/partitioner: module-2/partitioner.c module-2/main.c | $(BUILD)
	$(CC) $(CFLAGS) -o $@ module-2/partitioner.c module-2/main.c

$(BUILD)/formatter: module-3/formatter.c module-3/main.c | $(BUILD)
	$(CC) $(CFLAGS) -o $@ module-3/formatter.c module-3/main.c

$(BUILD)/distro-installer: module-2/partitioner.c module-3/formatter.c module-4/installer.c module-4/main.c | $(BUILD)
	$(CC) $(CFLAGS) -o $@ module-2/partitioner.c module-3/formatter.c module-4/installer.c module-4/main.c

$(BUILD)/test_pipeline: module-2/partitioner.c module-3/formatter.c module-4/installer.c integration/test_pipeline.c | $(BUILD)
	$(CC) $(CFLAGS) -o $@ module-2/partitioner.c module-3/formatter.c module-4/installer.c integration/test_pipeline.c

test: $(BUILD)/test_pipeline
	./$(BUILD)/test_pipeline

usb-distro: all
	bash module-1/build_usb_distro.sh

clean:
	rm -rf $(BUILD)
