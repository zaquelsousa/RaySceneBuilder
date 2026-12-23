CC = gcc

CFLAGS = -Wall -Wextra -g -I.

LIBS = -lraylib -lnfd -lGL -lm -lpthread -ldl -lrt -lX11

APP = scene-builder
TEST = test_runner

#TARGET = scene-builder
SRC = main.c cJSON.c camera.c sceneBuilder.c
TEST_SRC = tests/*.c sceneBuilder.c cJSON.c

all: $(APP)

$(APP): $(SRC)
	$(CC) $(CFLAGS) $(SRC) -o $(APP) $(LIBS)

$(TEST): $(TEST_SRC)
	$(CC) $(CFLAGS) $(TEST_SRC) -o $(TEST) $(LIBS)

test: $(TEST)
	./$(TEST)

clean:
	rm -f $(APP) $(TEST)
