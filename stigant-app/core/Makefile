CC = gcc
CFLAGS = -std=c11 -Wall -Wextra
MODULES = image preprocessing segmentation
CPPFLAGS = $(addprefix -I,$(MODULES)) \
           $(shell pkg-config --cflags sdl2 SDL2_image)
LDLIBS = $(shell pkg-config --libs sdl2 SDL2_image) -lm
OBJECTS = main.o image/image.o image/image_io.o image/components.o \
          preprocessing/preprocessing.o preprocessing/rotation.o \
          preprocessing/skew.o segmentation/segment.o segmentation/words.o \
          segmentation/segment_save.o
SKEW_OBJECTS = image/image.o image/image_io.o image/components.o \
               preprocessing/preprocessing.o preprocessing/rotation.o \
               preprocessing/skew.o
HEADERS = image/image.h image/image_io.h preprocessing/preprocessing.h \
          segmentation/segment.h segmentation/segment_save.h

# Neural network: no SDL, and no -std=c11 because csv.c uses POSIX getline
NN_CFLAGS = -Wall -Wextra -fsanitize=address -O3 -Iinclude
NN_LDLIBS = -lm

all: ocr

ocr: $(OBJECTS)
	$(CC) $(CFLAGS) $(OBJECTS) -o $@ $(LDLIBS)

%.o: %.c $(HEADERS)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

# Turns a straight image from -40 to 40 degrees, checks the estimated angle
skew_test: preprocessing/skew_test.o $(SKEW_OBJECTS)
	$(CC) $(CFLAGS) $^ -o $@ $(LDLIBS)

# PDF export demo, no library needed
export_pdf: export/main.c export/export.c export/export.h
	$(CC) $(CFLAGS) -Iexport export/main.c export/export.c -o $@ -lm

solver: solver/solver.c solver/main.c solver/solver.h
	$(CC) $(CFLAGS) solver/main.c solver/solver.c -o solver/solver

grid_gen: grid-gen/main.c grid-gen/grid-gen.c grid-gen/grid-gen.h
	$(CC) $(CFLAGS) -Isolver -Iinclude grid-gen/main.c grid-gen/grid-gen.c -o grid_gen

nn: neural_network_app ocr_nn nxor

neural_network/csv.o: neural_network/csv.c include/csv.h include/config.h
	$(CC) $(NN_CFLAGS) -c $< -o $@

neural_network_app: neural_network/main.c neural_network/csv.o
	$(CC) $(NN_CFLAGS) $< neural_network/csv.o -o $@ $(NN_LDLIBS)

ocr_nn: neural_network/ocr.c neural_network/csv.o
	$(CC) $(NN_CFLAGS) $< neural_network/csv.o -o $@ $(NN_LDLIBS)

nxor: neural_network/nxor.c
	$(CC) $(NN_CFLAGS) $< -o $@ $(NN_LDLIBS)

clean:
	rm -f $(OBJECTS) preprocessing/skew_test.o skew_test
	rm -f ocr export_pdf solver/solver grid_gen
	rm -f neural_network/csv.o neural_network_app ocr_nn nxor

.PHONY: all clean solver nn
