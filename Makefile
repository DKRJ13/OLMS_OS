CC = gcc
CFLAGS = -Wall -Wextra -pthread

SERVER_SRCS = server.c book.c user.c transaction.c utils.c
CLIENT_SRCS = client.c

all: server client

server: $(SERVER_SRCS)
	$(CC) $(CFLAGS) -o server $(SERVER_SRCS)

client: $(CLIENT_SRCS)
	$(CC) $(CFLAGS) -o client $(CLIENT_SRCS)

clean:
	rm -f server client a.out temp*.txt *.o

.PHONY: all clean
