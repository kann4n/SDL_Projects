# Compiler settings
CC = gcc
CFLAGS = -Wall -Wextra -O2 $(shell pkg-config --cflags sdl3 sdl3-image)
LIBS = $(shell pkg-config --libs sdl3 sdl3-image) -lm

# Target executable name
TARGET = space_sim

# Explicit source file inputs
SRCS = space_sim.c body.c textures.c

# Default rule
all: $(TARGET)

# Compile everything directly into the final executable in one shot
$(TARGET): $(SRCS) body.h textures.h
	$(CC) $(CFLAGS) -o $(TARGET) $(SRCS) $(LIBS)

# Clean up build artifacts (only needs to remove the binary now!)
clean:
	rm -f $(TARGET)

.PHONY: all clean