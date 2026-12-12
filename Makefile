CORE = stigant-app/core
IMAGES = level_1_image_1 level_1_image_2 level_2_image_1

all: core app

core:
	$(MAKE) -C $(CORE) all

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

clean:
	$(MAKE) -C $(CORE) clean
	$(MAKE) -C stigant-app clean
	rm -rf demo

.PHONY: all core app demo clean
