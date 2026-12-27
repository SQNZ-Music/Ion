CXX ?= g++
OPT = -std=c++17 -O3 -ffast-math -w

all: plugin render

plugin:
	$(MAKE) -C dpf/dgl opengl
	$(MAKE) -C plugin

# Intel und Apple Silicon in einem Paket. Die Schalter kommen ueber die Umgebung, damit plugin/Makefile
# sein -std ergaenzen kann. Die SSE-Schalter des Frameworks gelten nicht fuer Apple Silicon.
MACFLAGS = -arch x86_64 -arch arm64 -mmacosx-version-min=10.15
plugin-mac: export CFLAGS = $(MACFLAGS)
plugin-mac: export CXXFLAGS = $(MACFLAGS)
plugin-mac: export LDFLAGS = $(MACFLAGS)
plugin-mac:
	$(MAKE) -C dpf/dgl opengl CPU_I386_OR_X86_64=
	$(MAKE) -C plugin CPU_I386_OR_X86_64=

render: tools/render.cpp src/*.h
	$(CXX) $(OPT) -o $@ tools/render.cpp

test:
	$(CXX) $(OPT) -o testlauf tests/test.cpp
	./testlauf messpaket/Einzelpatches/*.syx

# braucht python3 mit numpy
messpaket: render
	for p in A B C; do python3 tools/messpaket.py messpaket $$p || exit 1; done
	python3 tools/anleitung.py messpaket

.PHONY: all plugin plugin-mac test messpaket
