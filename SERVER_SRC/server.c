#include "server.h"
#include "../USERS/user.h"
#include "../BOOKS/book.h"
#include "../TRANSACTION/transaction.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netinet/in.h>

int admin(int *newsock, char *buffer, int ret) {
	char password[100];
	int result = read(*newsock, password, sizeof(password) - 1);
	if (result < 0) {
		perror("Error reading from socket");
		return -1;
	}
	password[result] = '\0';
	if (strcmp(password, "admin") == 0) {
		write(*newsock, "Login successful", 17);
	} else {
		write(*newsock, "Login failed", 13);
	}
	return 1;
}

void *client_handler(void *arg) {
	int nsd = *(int*)arg;
	char buffer[1024];
	int ret;
	while (1) {
		ret = read(nsd, buffer, sizeof(buffer) - 1);
		if (ret <= 0) {
			if (ret < 0) perror("Error reading from socket");
			else printf("Client closed the connection\n");
			close(nsd);
			free(arg);
			return NULL;
		}
		buffer[ret] = '\0';
		printf("User chose: %s\n", buffer);
		if (strcmp(buffer, "admin") == 0) {
			admin(&nsd, buffer, ret);
		} else if (strcmp(buffer, "login") == 0) {
			login_user(&nsd, buffer, ret);
		} else if (strcmp(buffer, "register") == 0) {
			register_user(&nsd, buffer, ret);
		} else if (strcmp(buffer, "forgot") == 0) {
			forgot_password(&nsd, buffer, ret);
		} else if (strcmp(buffer, "A1") == 0) {
			add_book(&nsd, buffer, ret);
		} else if (strcmp(buffer, "A2") == 0) {
			search_book(&nsd, buffer, ret);
		} else if (strcmp(buffer, "A3") == 0) {
			delete_book(&nsd, buffer, ret);
		} else if (strcmp(buffer, "A4") == 0) {
			update_stock(&nsd, buffer, ret);
		} else if (strcmp(buffer, "A5") == 0) {
			admin_view_books(&nsd, buffer, ret);
		} else if (strcmp(buffer, "A6") == 0) {
			add_member(&nsd, buffer, ret);
		} else if (strcmp(buffer, "A7") == 0) {
			delete_member(&nsd, buffer, ret);
		} else if (strcmp(buffer, "A8") == 0) {
			view_members(&nsd, buffer, ret);
		} else if (strcmp(buffer, "A9") == 0) {
			view_transactions(&nsd, buffer, ret);
		} else if (strcmp(buffer, "A0") == 0) {
			close(nsd);
			printf("Client closed the connection\n");
			free(arg);
			return NULL;
		} else if (strcmp(buffer, "M1") == 0) {
			search_book(&nsd, buffer, ret);
		} else if (strcmp(buffer, "M2") == 0) {
			view_books(&nsd, buffer, ret);
		} else if (strcmp(buffer, "M3") == 0) {
			borrow_book(&nsd, buffer, ret);
		} else if (strcmp(buffer, "M4") == 0) {
			return_book(&nsd, buffer, ret);
		} else if (strcmp(buffer, "M5") == 0) {
			forgot_password(&nsd, buffer, ret);
		} else if (strcmp(buffer, "M0") == 0) {
			close(nsd);
			printf("Client closed the connection\n");
			free(arg);
			return NULL;
		} else if (strcmp(buffer, "end") == 0) {
			printf("Client closed the connection\n");
			close(nsd);
			free(arg);
			return NULL;
		} else {
			printf("Invalid choice\n");
		}
	}
	close(nsd);
	free(arg);
	return NULL;
}

int main() {
	struct sockaddr_in server, cli;
	int sock;
	printf("Server started\n");
	sock = socket(AF_INET, SOCK_STREAM, 0);
	bzero(&server, sizeof(server));
	if (sock == -1) {
		perror("Could not create socket\n");
		exit(1);
	}
	server.sin_family = AF_INET;
	server.sin_addr.s_addr = INADDR_ANY;
	server.sin_port = htons(8595);
	if (bind(sock, (struct sockaddr *)&server, sizeof(server)) < 0) {
		perror("Bind failed\n");
		exit(1);
	}
	if (listen(sock, 50) < 0) {
		perror("Listen failed\n");
		exit(1);
	}
	printf("Server listening on port %d\n", ntohs(server.sin_port));
	while (1) {
		int len = sizeof(cli);
		int *nsd = malloc(sizeof(int));
		*nsd = accept(sock, (struct sockaddr*)&cli, &len);
		pthread_t tid;
		pthread_create(&tid, NULL, client_handler, (void*)nsd);
	}
	close(sock);
	return 0;
}
