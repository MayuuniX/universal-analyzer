CC      = cc
CFLAGS  = -O2 -g -std=c11 -D_POSIX_C_SOURCE=200809L -D_DEFAULT_SOURCE -Wall -Wextra -Wno-unused-parameter -Wno-format-truncation
BUILD   = build
LIB     = $(BUILD)/libanalyzer.a
GTK_CFLAGS := $(shell pkg-config --cflags gtk+-3.0 2>/dev/null)
GTK_LIBS   := $(shell pkg-config --libs   gtk+-3.0 2>/dev/null)

LIB_SRCS = src/engine.c src/engine_projects.c src/engine_binary.c \
           src/engine_system.c src/engine_measure.c src/engine_systeminfo.c src/scanlog.c src/engine_sec.c src/engine_deps.c src/engine_build.c src/engine_trace.c src/engine_watch.c src/engine_interrogate.c src/engine_harvest.c src/engine_trainer.c src/engine_runtime.c src/engine_guff.c src/engine_grobe.c src/engine_rag.c src/engine_blueprint.c src/engine_sec.c src/engine_deps.c src/engine_build.c src/engine_report.c \
           src/settings.c src/i18n.c src/sysmon.c src/themes.c
ifneq ($(wildcard src/engine_intel.c),)
LIB_SRCS += src/engine_intel.c
endif

LIB_OBJS = $(patsubst src/%.c,$(BUILD)/%.o,$(LIB_SRCS))

all: $(BUILD)/analyzer-cli $(BUILD)/analyzer-gtk

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/%.o: src/%.c | $(BUILD)
	$(CC) $(CFLAGS) -Isrc -c $< -o $@

$(LIB): $(LIB_OBJS)
	ar rcs $@ $^

$(BUILD)/analyzer-cli: src/gui_cli.c $(LIB)
	$(CC) $(CFLAGS) -Isrc src/gui_cli.c $(LIB) -o $@

$(BUILD)/analyzer-gtk: src/gui_gtk.c $(LIB)
	$(CC) $(CFLAGS) $(GTK_CFLAGS) -Isrc src/gui_gtk.c $(LIB) $(GTK_LIBS) -o $@

clean:
	rm -rf $(BUILD)

.PHONY: all clean
