CXX ?= g++
OPT = -std=c++17 -O3 -ffast-math -w

all: plugin render

plugin:
	$(MAKE) -C dpf/dgl opengl
	$(MAKE) -C plugin

render: tools/render.cpp src/*.h
	$(CXX) $(OPT) -o $@ tools/render.cpp

test:
	$(CXX) $(OPT) -o testlauf tests/test.cpp
	./testlauf messpaket/Einzelpatches/*.syx

# braucht python3 mit numpy
messpaket: render
	for p in A B C; do python3 tools/messpaket.py messpaket $$p || exit 1; done
	python3 tools/anleitung.py messpaket

.PHONY: all plugin test messpaket
