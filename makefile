
CC = gcc
CFLAGS = -Wall -g -std=c11
LDFLAGS =

SRCS = main.c hashmap.c
OBJS = $(SRCS:.c=.o)

TARGET = dist_map_server

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(LDFLAGS) -o $(TARGET) $(OBJS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET) hashmap.dat

.PHONY: all clean
