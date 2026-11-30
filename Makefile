CC = gcc
CFLAGS = -Wall -Wextra -g

TARGET = download
SRC = src/main.c src/url.c

$(TARGET): $(SRC) src/url.h
	$(CC) $(CFLAGS) $(SRC) -o $(TARGET)

clean:
	rm -f $(TARGET)

.PHONY: clean