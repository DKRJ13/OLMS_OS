#include "book.h"
#include "../UTILS/utils.h"


// Add a new book
int add_book(int *newsock, char *buffer, int ret) {
	char book_name[MAX_NAME_LEN];
	int stock;
	memset(buffer, 0, BUFFER_SIZE);
	ret = read(*newsock, buffer, BUFFER_SIZE - 1);
	if (ret < 0) { perror("Error reading from socket"); return -1; }
	buffer[ret] = '\0';
	strncpy(book_name, buffer, MAX_NAME_LEN);
	memset(buffer, 0, BUFFER_SIZE);
	ret = read(*newsock, buffer, BUFFER_SIZE - 1);
	if (ret < 0) { perror("Error reading from socket"); return -1; }
	buffer[ret] = '\0';
	stock = atoi(buffer);
	FILE *books = fopen("books.txt", "a");
	if (!books) {
		perror("Error opening books.txt");
		write(*newsock, "Error: Could not open books.txt", 31);
		return -1;
	}
	struct flock lock = {F_WRLCK, SEEK_SET, 0, 0, getpid()};
	int fd = fileno(books);
	fcntl(fd, F_SETLKW, &lock);
	fprintf(books, "%s %d\n", book_name, stock);
	lock.l_type = F_UNLCK; fcntl(fd, F_SETLK, &lock); fclose(books);
	write(*newsock, "Book added\n", 11);
	return 1;
}

// Search for a book
int search_book(int *newsock, char *buffer, int ret) {
	char book_name[MAX_NAME_LEN];
	memset(buffer, 0, BUFFER_SIZE);
	ret = read(*newsock, buffer, BUFFER_SIZE - 1);
	if (ret < 0) { perror("Error reading from socket"); return -1; }
	buffer[ret] = '\0';
	strncpy(book_name, buffer, MAX_NAME_LEN);
	FILE *books = fopen("books.txt", "r");
	if (!books) {
		perror("Error opening books.txt");
		write(*newsock, "Error: Could not open books.txt", 31);
		return -1;
	}
	struct flock lock = {F_WRLCK, SEEK_SET, 0, 0, getpid()};
	int fd = fileno(books);
	fcntl(fd, F_SETLKW, &lock);
	char temp[MAX_NAME_LEN];
	int found = 0;
	while (fscanf(books, "%s", temp) != EOF) {
		if (strcmp(temp, book_name) == 0) { found = 1; break; }
	}
	lock.l_type = F_UNLCK; fcntl(fd, F_SETLK, &lock); fclose(books);
	if (found) write(*newsock, "Book found\n", 11);
	else write(*newsock, "Book not found\n", 15);
	return 1;
}

// Delete a book
int delete_book(int *newsock, char *buffer, int ret) {
	char book_name[MAX_NAME_LEN];
	memset(buffer, 0, BUFFER_SIZE);
	ret = read(*newsock, buffer, BUFFER_SIZE - 1);
	if (ret < 0) { perror("Error reading from socket"); return -1; }
	buffer[ret] = '\0';
	strncpy(book_name, buffer, MAX_NAME_LEN);
	FILE *books = fopen("books.txt", "r");
	if (!books) {
		perror("Error opening books.txt");
		write(*newsock, "Error: Could not open books.txt", 31);
		return -1;
	}
	struct flock lock = {F_WRLCK, SEEK_SET, 0, 0, getpid()};
	int fd = fileno(books);
	fcntl(fd, F_SETLKW, &lock);
	FILE *temp = fopen("temp.txt", "w");
	if (!temp) { perror("Error opening temp.txt"); fclose(books); return -1; }
	struct flock lock1 = {F_WRLCK, SEEK_SET, 0, 0, getpid()};
	int fd1 = fileno(temp);
	fcntl(fd1, F_SETLKW, &lock1);
	char temp1[MAX_NAME_LEN];
	int temp2, found = 0;
	while (fscanf(books, "%s %d", temp1, &temp2) != EOF) {
		if (strcmp(temp1, book_name) == 0) { found = 1; continue; }
		fprintf(temp, "%s %d\n", temp1, temp2);
	}
	lock1.l_type = F_UNLCK; fcntl(fd1, F_SETLK, &lock1);
	lock.l_type = F_UNLCK; fcntl(fd, F_SETLK, &lock);
	fclose(books); fclose(temp);
	remove("books.txt"); rename("temp.txt", "books.txt");
	if (found) write(*newsock, "Book deleted\n", 13);
	else write(*newsock, "Book not found\n", 15);
	return 1;
}

// Update stock for a book
int update_stock(int *newsock, char *buffer, int ret) {
	char book_name[MAX_NAME_LEN];
	int stock;
	memset(buffer, 0, BUFFER_SIZE);
	ret = read(*newsock, buffer, BUFFER_SIZE - 1);
	if (ret < 0) { perror("Error reading from socket"); return -1; }
	buffer[ret] = '\0';
	strncpy(book_name, buffer, MAX_NAME_LEN);
	memset(buffer, 0, BUFFER_SIZE);
	ret = read(*newsock, buffer, BUFFER_SIZE - 1);
	if (ret < 0) { perror("Error reading from socket"); return -1; }
	buffer[ret] = '\0';
	stock = atoi(buffer);
	FILE *books = fopen("books.txt", "r");
	if (!books) {
		perror("Error opening books.txt");
		write(*newsock, "Error: Could not open books.txt", 31);
		return -1;
	}
	struct flock lock = {F_WRLCK, SEEK_SET, 0, 0, getpid()};
	int fd = fileno(books);
	fcntl(fd, F_SETLKW, &lock);
	FILE *temp = fopen("temp.txt", "w");
	if (!temp) { perror("Error opening temp.txt"); fclose(books); return -1; }
	struct flock lock1 = {F_WRLCK, SEEK_SET, 0, 0, getpid()};
	int fd1 = fileno(temp);
	fcntl(fd1, F_SETLKW, &lock1);
	char temp1[MAX_NAME_LEN];
	int temp3, found = 0;
	while (fscanf(books, "%s %d", temp1, &temp3) != EOF) {
		if (strcmp(temp1, book_name) == 0) {
			found = 1;
			fprintf(temp, "%s %d\n", temp1, stock);
		} else {
			fprintf(temp, "%s %d\n", temp1, temp3);
		}
	}
	lock1.l_type = F_UNLCK; fcntl(fd1, F_SETLK, &lock1);
	lock.l_type = F_UNLCK; fcntl(fd, F_SETLK, &lock);
	fclose(books); fclose(temp);
	remove("books.txt"); rename("temp.txt", "books.txt");
	if (found) write(*newsock, "Stock updated\n", 14);
	else write(*newsock, "Book not found\n", 15);
	return 1;
}

// View all books (member)
int view_books(int *newsock, char *buffer, int ret) {
	FILE *books = fopen("books.txt", "r");
	if (!books) {
		perror("Error opening books.txt");
		write(*newsock, "Error: Could not open books.txt", 31);
		return -1;
	}
	struct flock lock = {F_WRLCK, SEEK_SET, 0, 0, getpid()};
	int fd = fileno(books);
	fcntl(fd, F_SETLKW, &lock);
	char temp1[MAX_NAME_LEN];
	int temp3;
	char tempbuf[128];
	while (fscanf(books, "%s %d", temp1, &temp3) != EOF) {
		snprintf(tempbuf, sizeof(tempbuf), "%s - %d\n", temp1, temp3);
		write(*newsock, tempbuf, strlen(tempbuf));
	}
	lock.l_type = F_UNLCK; fcntl(fd, F_SETLK, &lock);
	fclose(books);
	write(*newsock, "End of file", 11);
	return 1;
}

// View all books (admin, with stock)
int admin_view_books(int *newsock, char *buffer, int ret) {
	FILE *books = fopen("books.txt", "r");
	if (!books) {
		perror("Error opening books.txt");
		write(*newsock, "Error: Could not open books.txt", 31);
		return -1;
	}
	struct flock lock = {F_WRLCK, SEEK_SET, 0, 0, getpid()};
	int fd = fileno(books);
	fcntl(fd, F_SETLKW, &lock);
	char temp1[MAX_NAME_LEN];
	int temp2;
	char temp3[32];
	while (fscanf(books, "%s %d", temp1, &temp2) != EOF) {
		write(*newsock, temp1, strlen(temp1));
		write(*newsock, " - ", 3);
		sprintf(temp3, "%d", temp2);
		write(*newsock, temp3, strlen(temp3));
		write(*newsock, "\n", 1);
	}
	lock.l_type = F_UNLCK; fcntl(fd, F_SETLK, &lock);
	fclose(books);
	write(*newsock, "End of file", 11);
	return 1;
}
