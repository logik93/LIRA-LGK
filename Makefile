.DEFAULT_GOAL := all
NAME = LYRA-LGK
FILES_DSP = Plugin.cpp
FILES_UI = Editor.cpp
NOOPT = true
DPF_PATH ?= $(CURDIR)/vendor/DPF
DPF_BUILD_DIR = $(CURDIR)/build/$(notdir $(CXX))
DPF_TARGET_DIR = $(CURDIR)/bin
CXXFLAGS += -std=gnu++17
ifneq ($(MAKECMDGOALS),test)
include $(DPF_PATH)/Makefile.plugins.mk
endif

.PHONY: all test
all: vst3 clap

test:
	mkdir -p build
	$(CXX) -std=c++17 -O2 -Wall -Wextra -pedantic tests/dsp.cpp -o build/test
	./build/test
	$(CXX) -std=c++17 tests/presets.cpp -o build/test-presets
	HOME=$$(mktemp -d) ./build/test-presets

$(DPF_BUILD_DIR)/Editor.cpp.o: build/font.inc
build/font.inc: assets/Orbitron.ttf
	mkdir -p build
	od -An -v -tu1 $< | awk '{for(i=1;i<=NF;i++) printf "%s,", $$i; print ""}' > $@
