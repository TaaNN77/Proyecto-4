# Makefile for C Wireframe Renderer

CC      = gcc
CFLAGS  = -Wall -Wextra -O2 -std=c99
LDFLAGS = -lm

TARGET  = wireframe
SRCS    = main.c math_ops.c model.c renderer.c
OBJS    = $(SRCS:.c=.o)

# Default target: builds with default double precision float
all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS) $(LDFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# Run the program with default box model
run: $(TARGET)
	./$(TARGET) box.txt output.bmp

# Compile using integer / fixed-point type (NUM_TYPE=2)
int_mode: clean
	$(MAKE) CFLAGS="$(CFLAGS) -DNUM_TYPE=2"

# Compile using single-precision float (NUM_TYPE=1)
float_mode: clean
	$(MAKE) CFLAGS="$(CFLAGS) -DNUM_TYPE=1"

# Clean build artifacts and output images
clean:
	rm -f $(OBJS) $(TARGET) output.bmp output.ppm

.PHONY: all run int_mode float_mode clean
