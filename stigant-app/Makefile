CC        = gcc
LIBS_NAME = gtk+-3.0 fontconfig

# ':=' -> pkg-config is run once, not once per use
PKG_CFLAGS := $(shell pkg-config --cflags $(LIBS_NAME))
PKG_LIBS   := $(shell pkg-config --libs $(LIBS_NAME))

CORE_INC = -Icore/grid-gen -Icore/solver -Icore/include -Icore/image \
           -Icore/preprocessing -Icore/segmentation -Icore/export
CFLAGS = -Wall -Isrc -Iutils/linked-list $(CORE_INC) $(PKG_CFLAGS) \
         -DFONT_DIR=\"$(CURDIR)/src/assets/fonts/\"
LIBS   = $(PKG_LIBS) -lm

# Parallel build by default (use all cores)
NPROC     := $(shell nproc 2>/dev/null || sysctl -n hw.ncpu 2>/dev/null || echo 4)
MAKEFLAGS += -j$(NPROC)

SRC = src/main.c \
      src/style/stigant-style.c \
      src/window/main/stigant-window.c \
      src/window/main/controller/stigant-controller.c \
      src/window/main/model/stigant-model.c \
      src/window/generate/stigant-generate.c \
      src/window/generate/controller/stigant-generate-controller.c \
      src/window/generate/model/stigant-generate-model.c \
      src/window/generate/views/onboarding/stigant-generate-view-onboarding.c \
      src/window/generate/views/result/stigant-generate-view-result.c \
      src/window/solver/stigant-solver.c \
      src/window/solver/views/onboarding/stigant-solver-view-onboarding.c \
      src/window/solver/model/stigant-solver-model.c \
      src/window/solver/controller/stigant-solver-controller.c \
      src/window/solver/views/work/stigant-solver-view-work.c \
      src/widgets/stigant-grid-builder.c \
      src/core-bridge/stigant-image-bridge.c \
      utils/linked-list/linked-list.c \
      core/grid-gen/grid-gen.c \
      core/image/image.c \
      core/image/components.c \
      core/preprocessing/preprocessing.c \
      core/preprocessing/rotation.c \
      core/segmentation/segment.c \
      core/segmentation/words.c \
      core/neural_network/ocr.c \
      core/solver/solver.c \
      core/export/export.c

# Not compiled: core/image/image_io.c and core/segmentation/segment_save.c
# (PNG files with SDL, only for the core command line tool)

RES_XML   = src/assets/stigant.gresource.xml
RES_C     = src/build/stigant-resources.c
RES_DEPS := $(shell glib-compile-resources --sourcedir=src/assets --generate-dependencies $(RES_XML))

# Object files: build/release/... and build/debug/... (one .o per .c)
OBJ_REL = $(addprefix build/release/,$(SRC:.c=.o) $(RES_C:.c=.o))
OBJ_DBG = $(addprefix build/debug/,$(SRC:.c=.o) $(RES_C:.c=.o))

# Every .o depends on every header: changing a .h rebuilds everything (no .d files)
HEADERS := $(shell find src utils core -name '*.h')

stigant: $(OBJ_REL)
	$(CC) $^ -o $@ $(LIBS)

build/release/%.o: %.c $(HEADERS)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(RES_C): $(RES_XML) $(RES_DEPS)
	@mkdir -p $(dir $@)
	glib-compile-resources --sourcedir=src/assets --target=$@ --generate-source $<

run: stigant
	./stigant

# Debug build with AddressSanitizer (leak report printed when the app closes)
stigant-debug: $(OBJ_DBG)
	$(CC) -g -fsanitize=address $^ -o $@ $(LIBS)

build/debug/%.o: %.c $(HEADERS)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -g -fsanitize=address -c $< -o $@

debug: stigant-debug
	LSAN_OPTIONS=suppressions=lsan.supp ./stigant-debug

clean:
	rm -rf stigant stigant-debug build $(dir $(RES_C))

.PHONY: run debug clean
