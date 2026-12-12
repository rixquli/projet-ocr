CORE = stigant-app/core
IMAGES = level_1_image_1 level_1_image_2 level_2_image_1

all: core app

core:
	$(MAKE) -C $(CORE) all export_pdf

app:
	$(MAKE) -C stigant-app

# Runs the preprocessing on the test images, output in demo/
demo: core
	@for image in $(IMAGES); do \
	    mkdir -p demo/$$image; \
	    echo "== $$image"; \
	    $(CORE)/ocr $(CORE)/data/test_images/$$image.png demo/$$image \
	        --auto --words || exit 1; \
	done
	$(CORE)/export_pdf demo/solved.pdf $(CORE)/data/test_images/grid.txt \
	    horizontal hello world epita
	@echo "== demo/solved.pdf"

# Code style (.clang-format): 80 columns max, no trailing whitespace
FORMAT_FILES = $(shell git ls-files '*.c' '*.h')

format:
	clang-format -i $(FORMAT_FILES)

check-format:
	clang-format --dry-run --Werror $(FORMAT_FILES)

clean:
	$(MAKE) -C $(CORE) clean
	$(MAKE) -C stigant-app clean
	rm -rf demo

.PHONY: all core app demo format check-format clean
