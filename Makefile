CC = gcc
CFLAGS = -Wall -Wextra -g

TARGET = download
SRC = src/main.c src/url.c src/connection.c
HEADERS = src/url.h src/connection.h

$(TARGET): $(SRC) $(HEADERS)
	$(CC) $(CFLAGS) $(SRC) -o $(TARGET)

clean:
	rm -f $(TARGET)

.PHONY: clean