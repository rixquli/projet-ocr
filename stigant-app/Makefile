CC     = gcc
CFLAGS = -Wall -Isrc -Iutils/linked-list \
         -Icore/grid-gen -Icore/solver -Icore/include -Icore/image \
         -Icore/preprocessing -Icore/segmentation -Icore/pdf_export \
         `pkg-config --cflags gtk+-3.0 fontconfig` \
         -DFONT_DIR=\"$(CURDIR)/src/assets/fonts/\" \
         -DWEIGHTS_FILE=\"$(CURDIR)/core/data/weights.bin\"
LIBS   = `pkg-config --libs gtk+-3.0 fontconfig` -lm

SRC = src/main.c \
      src/style/stigant-style.c \
      src/widgets/stigant-grid-builder.c \
      src/core-bridge/stigant-image-bridge.c \
      src/window/main/stigant-window.c \
      src/window/main/model/stigant-model.c \
      src/window/main/controller/stigant-controller.c \
      src/window/generate/stigant-generate.c \
      src/window/generate/model/stigant-generate-model.c \
      src/window/generate/controller/stigant-generate-controller.c \
      src/window/generate/views/onboarding/stigant-generate-view-onboarding.c \
      src/window/generate/views/result/stigant-generate-view-result.c \
      src/window/solver/stigant-solver.c \
      src/window/solver/model/stigant-solver-model.c \
      src/window/solver/controller/stigant-solver-controller.c \
      src/window/solver/views/onboarding/stigant-solver-view-onboarding.c \
      src/window/solver/views/work/stigant-solver-view-work.c \
      utils/linked-list/linked-list.c \
      core/grid-gen/grid-gen.c \
      core/image/image.c \
      core/image/components.c \
      core/preprocessing/preprocessing.c \
      core/preprocessing/rotation.c \
      core/preprocessing/skew.c \
      core/segmentation/segment.c \
      core/segmentation/words.c \
      core/neural_network/ocr.c \
      core/solver/solver.c \
      core/pdf_export/export-pdf.c \
      src/build/stigant-resources.c

stigant:
	mkdir -p src/build
	glib-compile-resources --sourcedir=src/assets --target=src/build/stigant-resources.c \
	                       --generate-source src/assets/stigant.gresource.xml
	$(CC) $(CFLAGS) $(SRC) -o stigant $(LIBS)

run: stigant
	./stigant

clean:
	rm -rf stigant build src/build

.PHONY: stigant run clean
