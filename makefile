CC = gcc

CFLAGS = -Wall -Wextra -g

LIBS = -lraylib -lnfd -lGL -lm -lpthread -ldl -lrt -lX11

TARGET = scene-builder
SRC = main.c cJSON.c camera.c

all:
	$(CC) $(SRC) -o $(TARGET) $(CFLAGS) $(LIBS)

clean:
	rm -f $(TARGET)

