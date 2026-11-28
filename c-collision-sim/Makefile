CC      = gcc
CFLAGS  = -Wall -Wextra -O2 -Iinclude $(shell sdl2-config --cflags)
LDFLAGS = -lm $(shell sdl2-config --libs)

SRCS    = src/main.c src/physics.c src/render_term.c src/render_window.c
OBJS    = $(SRCS:.c=.o)
TARGET  = collision_sim

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(OBJS) -o $(TARGET) $(LDFLAGS)

clean:
	rm -f $(OBJS) $(TARGET)

.PHONY: all clean
