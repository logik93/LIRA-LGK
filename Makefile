.DEFAULT_GOAL := all
NAME = LYRA-LGK
FILES_DSP = Plugin.cpp
FILES_UI = Editor.cpp
NOOPT = true
DPF_PATH ?= $(CURDIR)/vendor/DPF
DPF_BUILD_DIR = $(CURDIR)/build/$(notdir $(CXX))
DPF_TARGET_DIR ?= $(CURDIR)/bin
CXXFLAGS += -std=gnu++17
ifneq ($(MAKECMDGOALS),test)
override CXXFLAGS += -I$(CURDIR)/vendor/libpd/libpd_wrapper -I$(CURDIR)/vendor/libpd/pure-data/src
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

ifneq ($(MAKECMDGOALS),test)
PD_TARGET = $(if $(findstring apple,$(TARGET_MACHINE)),$(firstword $(subst -, ,$(TARGET_MACHINE))),$(if $(findstring aarch64,$(AR)),$(if $(findstring mingw,$(AR)),wa,la),$(if $(findstring mingw,$(AR)),win,native)))
PD_BUILD = $(CURDIR)/build/pd-$(PD_TARGET)
PD_STATIC = $(PD_BUILD)/libs/libpd.a
EXTRA_DSP_LIBS += $(PD_STATIC)
ifeq ($(WINDOWS),true)
EXTRA_DSP_LIBS += -lws2_32 -lpthread
endif
$(DPF_BUILD_DIR)/Plugin.cpp.o: build/reference.inc $(PD_STATIC)
build/reference.inc: scripts/embed.py $(wildcard original/*.pd original/abs/*.pd)
	mkdir -p build
	python3 scripts/embed.py > $@.tmp
	mv $@.tmp $@
$(PD_STATIC): scripts/pd.sh
	+$(if $(findstring apple,$(TARGET_MACHINE)),MAKEFLAGS=) bash scripts/pd.sh "$(PD_BUILD)" CC="$(CC)" AR="$(AR)" $(if $(findstring apple,$(TARGET_MACHINE)),UNAME=Darwin) $(if $(filter true,$(WINDOWS)),OS=Windows_NT) ADDITIONAL_CFLAGS="$(CFLAGS) $(filter --sysroot=%,$(LDFLAGS))"
endif
