# Sillage build
#
#   make            build for this machine (needs SDL2 and OpenGL ES 2 headers)
#   make run        build and play in a window
#   make test       scripted playthrough with memory checks (needs a display or xvfb-run)
#   make cross      build for one architecture: ARCH=aarch64 (default), armhf or x86_64
#   make package    build all three and create the PortMaster package in dist/
#   make lint       check scripts and workflows (needs shellcheck and actionlint)
#   make format     reformat the sources with clang-format

VERSION := $(shell cat VERSION)
CXX     ?= g++
ARCH    ?= aarch64
B       := build
SRC     := $(wildcard src/*.h src/*.inc src/main.cpp)
LANGS   := $(B)/gen/lang_fr.inc $(B)/gen/lang_en.inc
FLAGS   := -std=c++20 -DSILLAGE_VERSION='"$(VERSION)"' -I$(B)/gen
SDL     := $(shell sdl2-config --cflags --libs 2>/dev/null || echo -lSDL2)

.PHONY: all run test cross package lint format clean

all: $(B)/sillage

# The two built-in languages are embedded as C strings.
$(B)/gen/lang_%.inc: lang/lang-%.txt tools/embed.py
	@mkdir -p $(@D)
	python3 tools/embed.py $< $@

$(B)/sillage: $(SRC) $(LANGS) VERSION
	$(CXX) $(FLAGS) -O2 src/main.cpp -o $@ $(SDL)

run: all
	cd lang && SILLAGE_WINDOW=1 SILLAGE_CONF=../$(B)/conf ../$(B)/sillage

$(B)/sillage-test: $(SRC) $(LANGS) tests/playthrough.h VERSION
	$(CXX) $(FLAGS) -O2 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined -DTESTS src/main.cpp -o $@ $(SDL)

test: $(B)/sillage-test
	bash tools/run_tests.sh $(B)/sillage-test

cross: $(LANGS)
	bash tools/cross.sh $(ARCH) $(VERSION)

package: $(LANGS)
	bash tools/cross.sh aarch64 $(VERSION)
	bash tools/cross.sh armhf $(VERSION)
	bash tools/cross.sh x86_64 $(VERSION)
	python3 tools/package.py

lint:
	shellcheck tools/*.sh
	shellcheck -S error port/sillage/Sillage.sh
	actionlint

format:
	clang-format -i src/*.h src/main.cpp tests/playthrough.h

clean:
	rm -rf $(B) dist
