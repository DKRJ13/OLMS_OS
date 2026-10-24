#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#define SERVER_PORT 8595
#define SERVER_IP "127.0.0.1"
#define BUFFER_SIZE 1024

void print_menu() {
    printf("\nLibrary Management System Client\n");
    printf("1. Register\n");
    printf("2. Login (Member)\n");
    printf("3. Forgot Password\n");
    printf("4. Admin Login\n");
    printf("5. Exit\n");
    printf("Enter your choice: ");
}

static void read_stream_until_eof(int sock, char *buffer) {
    while (1) {
        int n = read(sock, buffer, BUFFER_SIZE - 1);
        if (n <= 0) break;
        buffer[n] = '\0';
        char *eof_marker = strstr(buffer, "End of file");
        if (eof_marker != NULL) {
            *eof_marker = '\0';
            printf("%s", buffer);
            break;
        }
        printf("%s", buffer);
    }
}

int main() {
    int sock;
    struct sockaddr_in server_addr;
    char buffer[BUFFER_SIZE];
    int choice;

    sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }

    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(SERVER_PORT);
    server_addr.sin_addr.s_addr = inet_addr(SERVER_IP);

    if (connect(sock, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("Connection failed");
        close(sock);
        exit(EXIT_FAILURE);
    }

    while (1) {
        print_menu();
        if (scanf("%d", &choice) != 1) {
            while (getchar() != '\n');
            printf("Invalid choice.\n");
            continue;
        }
        getchar();
        if (choice == 1) {
            // Register
            write(sock, "register", 8);
            printf("Enter username: ");
            fgets(buffer, BUFFER_SIZE, stdin);
            if (strlen(buffer) >= BUFFER_SIZE-1 && buffer[BUFFER_SIZE-2] != '\n') {
                printf("Input too long! Max %d characters allowed.\n", BUFFER_SIZE-2);
                int c; while ((c = getchar()) != '\n' && c != EOF);
                buffer[0] = '\0';
                continue;
            }
            buffer[strcspn(buffer, "\n")] = 0;
            write(sock, buffer, strlen(buffer));
            printf("Enter password: ");
            fgets(buffer, BUFFER_SIZE, stdin);
            if (strlen(buffer) >= BUFFER_SIZE-1 && buffer[BUFFER_SIZE-2] != '\n') {
                printf("Input too long! Max %d characters allowed.\n", BUFFER_SIZE-2);
                int c; while ((c = getchar()) != '\n' && c != EOF);
                buffer[0] = '\0';
                continue;
            }
            buffer[strcspn(buffer, "\n")] = 0;
            write(sock, buffer, strlen(buffer));
            int n = read(sock, buffer, BUFFER_SIZE-1);
            if (n <= 0) break;
            buffer[n] = '\0';
            printf("%s\n", buffer);
        } else if (choice == 2) {
            // Member login
            write(sock, "login", 5);
            printf("Enter username: ");
            fgets(buffer, BUFFER_SIZE, stdin);
            buffer[strcspn(buffer, "\n")] = 0;
            write(sock, buffer, strlen(buffer));
            printf("Enter password: ");
            fgets(buffer, BUFFER_SIZE, stdin);
            buffer[strcspn(buffer, "\n")] = 0;
            write(sock, buffer, strlen(buffer));
            int n = read(sock, buffer, BUFFER_SIZE-1);
            if (n <= 0) break;
            buffer[n] = '\0';
            printf("%s\n", buffer);
            if (strcmp(buffer, "Login successful") == 0) {
                // Member menu
                int mchoice;
                while (1) {
                    printf("\nMember Menu:\n");
                    printf("1. Search Book\n2. View Books\n3. Borrow Book\n4. Return Book\n5. Forgot Password\n6. Logout\nEnter choice: ");
                    if (scanf("%d", &mchoice) != 1) {
                        while (getchar() != '\n');
                        printf("Invalid choice.\n");
                        continue;
                    }
                    while (getchar() != '\n');
                    if (mchoice == 1) {
                        write(sock, "M1", 2);
                        printf("Enter book name: ");
                        fgets(buffer, BUFFER_SIZE, stdin);
                        if (strlen(buffer) >= BUFFER_SIZE-1 && buffer[BUFFER_SIZE-2] != '\n') {
                            printf("Input too long! Max %d characters allowed.\n", BUFFER_SIZE-2);
                            int c; while ((c = getchar()) != '\n' && c != EOF);
                            buffer[0] = '\0';
                            continue;
                        }
                        buffer[strcspn(buffer, "\n")] = 0;
                        write(sock, buffer, strlen(buffer));
                        int n = read(sock, buffer, BUFFER_SIZE-1);
                        if (n <= 0) break;
                        buffer[n] = '\0';
                        printf("%s\n", buffer);
                    } else if (mchoice == 2) {
                        write(sock, "M2", 2);
                        printf("Books (name - count):\n");
                        read_stream_until_eof(sock, buffer);
                    } else if (mchoice == 3) {
                        write(sock, "M3", 2);
                        printf("Enter your username: ");
                        fgets(buffer, BUFFER_SIZE, stdin);
                        if (strlen(buffer) >= BUFFER_SIZE-1 && buffer[BUFFER_SIZE-2] != '\n') {
                            printf("Input too long! Max %d characters allowed.\n", BUFFER_SIZE-2);
                            int c; while ((c = getchar()) != '\n' && c != EOF);
                            buffer[0] = '\0';
                            continue;
                        }
                        buffer[strcspn(buffer, "\n")] = 0;
                        write(sock, buffer, strlen(buffer));
                        printf("Enter book name: ");
                        fgets(buffer, BUFFER_SIZE, stdin);
                        if (strlen(buffer) >= BUFFER_SIZE-1 && buffer[BUFFER_SIZE-2] != '\n') {
                            printf("Input too long! Max %d characters allowed.\n", BUFFER_SIZE-2);
                            int c; while ((c = getchar()) != '\n' && c != EOF);
                            buffer[0] = '\0';
                            continue;
                        }
                        buffer[strcspn(buffer, "\n")] = 0;
                        write(sock, buffer, strlen(buffer));
                        int n = read(sock, buffer, BUFFER_SIZE-1);
                        if (n <= 0) break;
                        buffer[n] = '\0';
                        printf("%s\n", buffer);
                    } else if (mchoice == 4) {
                        write(sock, "M4", 2);
                        printf("Enter your username: ");
                        fgets(buffer, BUFFER_SIZE, stdin);
                        if (strlen(buffer) >= BUFFER_SIZE-1 && buffer[BUFFER_SIZE-2] != '\n') {
                            printf("Input too long! Max %d characters allowed.\n", BUFFER_SIZE-2);
                            int c; while ((c = getchar()) != '\n' && c != EOF);
                            buffer[0] = '\0';
                            continue;
                        }
                        buffer[strcspn(buffer, "\n")] = 0;
                        write(sock, buffer, strlen(buffer));
                        printf("Enter book name: ");
                        fgets(buffer, BUFFER_SIZE, stdin);
                        if (strlen(buffer) >= BUFFER_SIZE-1 && buffer[BUFFER_SIZE-2] != '\n') {
                            printf("Input too long! Max %d characters allowed.\n", BUFFER_SIZE-2);
                            int c; while ((c = getchar()) != '\n' && c != EOF);
                            buffer[0] = '\0';
                            continue;
                        }
                        buffer[strcspn(buffer, "\n")] = 0;
                        write(sock, buffer, strlen(buffer));
                        int n = read(sock, buffer, BUFFER_SIZE-1);
                        if (n <= 0) break;
                        buffer[n] = '\0';
                        printf("%s\n", buffer);
                    } else if (mchoice == 5) {
                        write(sock, "M5", 2);
                        printf("Enter username: ");
                        fgets(buffer, BUFFER_SIZE, stdin);
                        if (strlen(buffer) >= BUFFER_SIZE-1 && buffer[BUFFER_SIZE-2] != '\n') {
                            printf("Input too long! Max %d characters allowed.\n", BUFFER_SIZE-2);
                            int c; while ((c = getchar()) != '\n' && c != EOF);
                            buffer[0] = '\0';
                            continue;
                        }
                        buffer[strcspn(buffer, "\n")] = 0;
                        write(sock, buffer, strlen(buffer));
                        int n = read(sock, buffer, BUFFER_SIZE-1);
                        if (n <= 0) break;
                        buffer[n] = '\0';
                        printf("%s\n", buffer);
                        if (strcmp(buffer, "Username found") == 0) {
                            printf("Enter new password: ");
                            fgets(buffer, BUFFER_SIZE, stdin);
                            buffer[strcspn(buffer, "\n")] = 0;
                            write(sock, buffer, strlen(buffer));
                            n = read(sock, buffer, BUFFER_SIZE-1);
                            if (n <= 0) break;
                            buffer[n] = '\0';
                            printf("%s\n", buffer);
                        }
                    } else if (mchoice == 6) {
                        write(sock, "M0", 2);
                        printf("Logging out...\n");
                        break;
                    } else {
                        printf("Invalid choice.\n");
                    }
                }
            }
        } else if (choice == 3) {
            // Forgot password
            write(sock, "forgot", 6);
            printf("Enter username: ");
            fgets(buffer, BUFFER_SIZE, stdin);
            buffer[strcspn(buffer, "\n")] = 0;
            write(sock, buffer, strlen(buffer));
            int n = read(sock, buffer, BUFFER_SIZE-1);
            if (n <= 0) break;
            buffer[n] = '\0';
            printf("%s\n", buffer);
            if (strcmp(buffer, "Username found") == 0) {
                printf("Enter new password: ");
                fgets(buffer, BUFFER_SIZE, stdin);
                buffer[strcspn(buffer, "\n")] = 0;
                write(sock, buffer, strlen(buffer));
                n = read(sock, buffer, BUFFER_SIZE-1);
                if (n <= 0) break;
                buffer[n] = '\0';
                printf("%s\n", buffer);
            }
        } else if (choice == 4) {
            // Admin login
            write(sock, "admin", 5);
            printf("Enter admin password: ");
            fgets(buffer, BUFFER_SIZE, stdin);
            buffer[strcspn(buffer, "\n")] = 0;
            write(sock, buffer, strlen(buffer));
            int n = read(sock, buffer, BUFFER_SIZE-1);
            if (n <= 0) break;
            buffer[n] = '\0';
            printf("%s\n", buffer);
            if (strcmp(buffer, "Login successful") == 0) {
                // Admin menu
                int achoice;
                while (1) {
                    printf("\nAdmin Menu:\n");
                    printf("1. Add Book\n2. Search Book\n3. Delete Book\n4. Update Stock\n5. View Books\n6. Add Member\n7. Delete Member\n8. View Members\n9. View Transactions\n10. Update Member\n11. Logout\nEnter choice: ");
                    if (scanf("%d", &achoice) != 1) {
                        while (getchar() != '\n');
                        printf("Invalid choice.\n");
                        continue;
                    }
                    while (getchar() != '\n');
                    if (achoice == 1) {
                        write(sock, "A1", 2);
                        printf("Enter book name: ");
                        fgets(buffer, BUFFER_SIZE, stdin);
                        buffer[strcspn(buffer, "\n")] = 0;
                        write(sock, buffer, strlen(buffer));
                        printf("Enter stock: ");
                        fgets(buffer, BUFFER_SIZE, stdin);
                        buffer[strcspn(buffer, "\n")] = 0;
                        write(sock, buffer, strlen(buffer));
                        int n = read(sock, buffer, BUFFER_SIZE-1);
                        if (n <= 0) break;
                        buffer[n] = '\0';
                        printf("%s\n", buffer);
                    } else if (achoice == 2) {
                        write(sock, "A2", 2);
                        printf("Enter book name: ");
                        fgets(buffer, BUFFER_SIZE, stdin);
                        buffer[strcspn(buffer, "\n")] = 0;
                        write(sock, buffer, strlen(buffer));
                        int n = read(sock, buffer, BUFFER_SIZE-1);
                        if (n <= 0) break;
                        buffer[n] = '\0';
                        printf("%s\n", buffer);
                    } else if (achoice == 3) {
                        write(sock, "A3", 2);
                        printf("Enter book name: ");
                        fgets(buffer, BUFFER_SIZE, stdin);
                        buffer[strcspn(buffer, "\n")] = 0;
                        write(sock, buffer, strlen(buffer));
                        int n = read(sock, buffer, BUFFER_SIZE-1);
                        if (n <= 0) break;
                        buffer[n] = '\0';
                        printf("%s\n", buffer);
                    } else if (achoice == 4) {
                        write(sock, "A4", 2);
                        printf("Enter book name: ");
                        fgets(buffer, BUFFER_SIZE, stdin);
                        buffer[strcspn(buffer, "\n")] = 0;
                        write(sock, buffer, strlen(buffer));
                        printf("Enter new stock: ");
                        fgets(buffer, BUFFER_SIZE, stdin);
                        buffer[strcspn(buffer, "\n")] = 0;
                        write(sock, buffer, strlen(buffer));
                        int n = read(sock, buffer, BUFFER_SIZE-1);
                        if (n <= 0) break;
                        buffer[n] = '\0';
                        printf("%s\n", buffer);
                    } else if (achoice == 5) {
                        write(sock, "A5", 2);
                        printf("Books:\n");
                        read_stream_until_eof(sock, buffer);
                    } else if (achoice == 6) {
                        write(sock, "A6", 2);
                        printf("Enter new member username: ");
                        fgets(buffer, BUFFER_SIZE, stdin);
                        buffer[strcspn(buffer, "\n")] = 0;
                        write(sock, buffer, strlen(buffer));
                        printf("Enter password: ");
                        fgets(buffer, BUFFER_SIZE, stdin);
                        buffer[strcspn(buffer, "\n")] = 0;
                        write(sock, buffer, strlen(buffer));
                        int n = read(sock, buffer, BUFFER_SIZE-1);
                        if (n <= 0) break;
                        buffer[n] = '\0';
                        printf("%s\n", buffer);
                    } else if (achoice == 7) {
                        write(sock, "A7", 2);
                        printf("Enter member username to delete: ");
                        fgets(buffer, BUFFER_SIZE, stdin);
                        buffer[strcspn(buffer, "\n")] = 0;
                        write(sock, buffer, strlen(buffer));
                        int n = read(sock, buffer, BUFFER_SIZE-1);
                        if (n <= 0) break;
                        buffer[n] = '\0';
                        printf("%s\n", buffer);
                    } else if (achoice == 8) {
                        write(sock, "A8", 2);
                        printf("Members:\n");
                        read_stream_until_eof(sock, buffer);
                    } else if (achoice == 9) {
                        write(sock, "A9", 2);
                        printf("Transactions:\n");
                        read_stream_until_eof(sock, buffer);
                    } else if (achoice == 10) {
                        write(sock, "A10", 3);
                        printf("Enter member username to update: ");
                        fgets(buffer, BUFFER_SIZE, stdin);
                        buffer[strcspn(buffer, "\n")] = 0;
                        write(sock, buffer, strlen(buffer));
                        printf("Enter new password: ");
                        fgets(buffer, BUFFER_SIZE, stdin);
                        buffer[strcspn(buffer, "\n")] = 0;
                        write(sock, buffer, strlen(buffer));
                        int n = read(sock, buffer, BUFFER_SIZE-1);
                        if (n <= 0) break;
                        buffer[n] = '\0';
                        printf("%s\n", buffer);
                    } else if (achoice == 11) {
                        write(sock, "A0", 2);
                        printf("Logging out...\n");
                        break;
                    } else {
                        printf("Invalid choice.\n");
                    }
                }
            }
        } else if (choice == 5) {
            write(sock, "end", 3);
            printf("Exiting...\n");
            break;
        } else {
            printf("Invalid choice.\n");
        }
    }
    close(sock);
    return 0;
}
