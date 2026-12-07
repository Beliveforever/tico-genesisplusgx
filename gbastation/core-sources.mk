CORE_DIR := .
HAVE_CHD := 1
TREMOR_SRC_DIR := ./core/sound/tremor
include libretro/Makefile.common
.PHONY: sources includes
sources:
	@echo $(SOURCES_C)
includes:
	@echo $(patsubst -I%,%,$(INCFLAGS))
