# ── Compiler settings ──────────────────────────────────────────────────────────
CXX      := g++
CXXFLAGS := -std=c++17 -O2 -Wall -Wextra

# ── SDL2 flags (via sdl2-config, installed by Homebrew) ───────────────────────
#   sdl2-config --cflags  → include path, e.g. -I/opt/homebrew/include/SDL2 -D_THREAD_SAFE
#   sdl2-config --libs    → link flags, e.g. -L/opt/homebrew/lib -lSDL2
#
#   The $(...) syntax runs a shell command at build time — like $() in bash.
#   This works for both Intel Macs (/usr/local) and Apple Silicon (/opt/homebrew).
SDL2_CFLAGS := $(shell sdl2-config --cflags)
SDL2_LIBS   := $(shell sdl2-config --libs)

CXXFLAGS += $(SDL2_CFLAGS)
LDFLAGS   := $(SDL2_LIBS)

────────────────────────────────────────────────────────────────────
SRCS   := main.cpp Renderer.cpp
OBJS   := $(SRCS:.cpp=.o)
TARGET := sim

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c -o $@ $<

clean:
	rm -f $(OBJS) $(TARGET)

.PHONY: all clean
