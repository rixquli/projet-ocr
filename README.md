# Projet OCR

Gayerie Adrien, Lipski Joel, Barrafitte Sohan, Privat Theo

## Build

The project needs a C compiler, pkg-config, SDL2 and SDL2_image for the core,
GTK 3 and fontconfig for the app. Check them on an EPITA machine:

    pkg-config --modversion sdl2 SDL2_image gtk+-3.0 fontconfig
    make

From the root, `make` builds the core and the GTK app, `make demo` runs the
preprocessing on the images of data/test_images (results in demo/), and
`make clean` removes everything. `make format` applies the code style of
.clang-format and `make check-format` only checks it.

The data/ directory at the root holds the test images, the trained weights
(weights.bin) and the CSV files of the neural network.

SDL2_image is a separate library from SDL2. It is used to load and save PNG
images. No image processing algorithm is delegated to it.

## App

Stigant is the GTK app. It has two modes, Solve and Generate:

    cd stigant-app
    make run

Solve imports a PNG of a word search. The image is straightened (the angle
can be corrected by hand), the grid and the word list are read by the neural
network, and each word found is circled on the grid.

Generate builds a grid of 10, 12 or 15 cells from a title and a list of 3 to
20 words. The solutions can be shown, the grid shuffled, and the result
exported as a PDF.

The app does not use SDL: images are loaded by GTK and passed to the core.

## Core

Build and run from stigant-app/core. Create the output directory first:

    cd stigant-app/core
    make
    mkdir -p output
    ./ocr input.png output

The program saves gray.png, contrast.png, binary.png and rotated.png in that
directory, one per preprocessing step. Existing files are replaced.

Preprocessing, in order:
- contrast stretching (the darkest and lightest 0.5% are ignored);
- optional 3x3 median filter against grain (`--median`); it also erases
  lines 1 pixel thick, so it is off by default;
- black and white with Sauvola's local threshold, which handles uneven
  lighting. Otsu's global threshold or a fixed one can be chosen instead;
- removal of black specks smaller than 1/20000 of the image, or than a quarter
  of an average letter if that is less, so that a thin I is kept;
- rotation of the gray image with bilinear interpolation, which is then made
  black and white again.

    ./ocr input.png output --otsu
    ./ocr input.png output --threshold 180

Rotate clockwise by 15 degrees, or estimate a correction between -30 and 30
(a 90 or 180 degree turn is not detected):

    ./ocr input.png output --rotate 15
    ./ocr input.png output --auto

rotated_auto.png shows the rotated gray image.

`--auto` relies on the dark lines of the grid. Without borders, use
`--auto-letters` instead: the angle, between -45 and 45, comes from the
alignment of the letters. components.png shows the letters used. With fewer
than 30 letters, only `--rotate` is applied. The two options cannot be combined:

    ./ocr input.png output --auto-letters

To check the estimate, skew_test turns a straight image from -40 to 40
degrees and prints the expected and estimated corrections:

    make skew_test
    ./skew_test ../../data/test_images/level_1_image_1.png

Extract a grid with visible borders, and also the word list next to it:

    ./ocr input.png output --grid
    ./ocr input.png output --words

The grid is returned as a LetterGrid: letters[row][column] is a 28 by 28
Image, saved as grid_ROW_COLUMN.png. The word list is everything outside the
grid with the height of a letter, grouped into lines, then into words. It is
returned as a WordList and saved as word_WORD_LETTER.png. Touching letters
are not split yet. The grid detector assumes long, dark, straight borders.
When there are none, `--grid` falls back on the letters: the grid box is the
largest block of rows of letters with the same ends, the letters are sorted
into rows and columns, and an empty cell is saved as a white image. A column
or row with letters in fewer than half of its cells is dropped: it is made of
pieces of faint grid lines.

To detect the word list automatically, even with no grid lines, titles,
pictures or a list in several columns:

    ./ocr input.png output --auto-letters --word-list

The grid box comes from the borders when there are some, otherwise from the
rows of letters with the same ends. Outside it, the components with the
height of the list letters are grouped into words by a horizontal smearing,
read column by column, then from top to bottom. Wide components are cut
where few pixels join two letters, a part still wider than 1.4 letters is cut
again, round bullets lined up in front of the
words are dropped, and words of a single letter are ignored. Letters are
saved as word_WORD_LETTER.png, and words.png shows one color per word with
its letters boxed in red. `--word-list` cannot be used with `--words`.

To inspect connected components in a rectangular area of rotated.png:

    ./ocr input.png output --components X Y WIDTH HEIGHT

Each extracted image is 28 by 28 pixels, with a black character on a white
background, fitted in a centered 20 by 20 area. Options can be combined:

    ./ocr input.png output --auto --words

Use a clean output directory when comparing runs: older letter files are not
automatically removed. `make clean` removes the executables and object files.

From code, `preprocess()` in preprocessing/preprocessing.h runs the whole
chain on a gray image.

## Neural network

The letter classifier takes a 28 by 28 image (784 inputs) and returns one
probability per letter, through a hidden layer of 256 neurons. The sizes are
in include/config.h. The app loads the trained weights from data/weights.bin.

neural_network/main.c evaluates the network on a test CSV. Without
data/weights.bin, it first trains on the CSV files it lists and saves the
weights. It is run from stigant-app/core. The large CSV files go in
data/_train and are not in the repository.

neural_network/utils/generate_letters draws training letters from font.ttf,
with SDL2_ttf: 10 images of 28 by 28 per character, with a random size and a
rotation of at most 10 degrees, saved as upper_A_00.png or lower_a_00.png:

    cd stigant-app/core/neural_network/utils/generate_letters
    make
    ./generate_letters

## Solver

The solver works on the probabilities of the network, not on letters. A word
is tried at every cell and in all eight directions, including backwards and
diagonals. The score is the sum of the logs of the probabilities of its
letters, and the best position is kept. A badly read letter lowers the score
but does not hide the word. A match with a low average score is reported as
doubtful.

It is called by the app through `get_solution()` in solver/solver.h.

## Grid generator

    make grid_gen
    ./grid_gen 12 normal CHAT CHIEN LAPIN

The size is 10, 12 or 15 and the difficulty easy, normal or hard. Easy places
the words to the right and down, normal adds two diagonals, hard uses the
eight directions. With no argument, it makes a hard 10 by 10 grid from a
default list. The program prints the grid, where each word was placed, and
checks that all of them can be found.
