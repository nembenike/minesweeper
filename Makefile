CC = cc
CFLAGS = -Wall -Wextra -std=c17
LDFLAGS = -lncurses -ltinfo
TARGET = minesweeper
SRC = main.c

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) -o $(TARGET) $(SRC) $(LDFLAGS)

clean:
	rm -f $(TARGET)

run: $(TARGET)
	./$(TARGET)

.PHONY: all clean run
