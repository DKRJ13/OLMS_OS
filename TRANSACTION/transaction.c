#include "transaction.h"
#include "../UTILS/utils.h"


// Borrow a book
int borrow_book(int *newsock, char *buffer, int ret) {
	char book_name[MAX_NAME_LEN];
	char username[MAX_NAME_LEN];
	memset(buffer, 0, BUFFER_SIZE);
	ret = read(*newsock, buffer, BUFFER_SIZE - 1);
	if (ret < 0) { perror("Error reading from socket"); return -1; }
	buffer[ret] = '\0';
	strncpy(username, buffer, MAX_NAME_LEN);
	memset(buffer, 0, BUFFER_SIZE);
	ret = read(*newsock, buffer, BUFFER_SIZE - 1);
	if (ret < 0) { perror("Error reading from socket"); return -1; }
	buffer[ret] = '\0';
	strncpy(book_name, buffer, MAX_NAME_LEN);
	FILE *books = fopen("books.txt", "r");
	FILE *temp = fopen("temp.txt", "w");
	if (!books || !temp) {
		perror("Error opening file");
		write(*newsock, "Error: Could not open books.txt", 31);
		if (books) fclose(books);
		if (temp) fclose(temp);
		return -1;
	}
	struct flock lock = {F_WRLCK, SEEK_SET, 0, 0, getpid()};
	int fd = fileno(books);
	fcntl(fd, F_SETLKW, &lock);
	char temp1[MAX_NAME_LEN];
	int temp2, found = 0;
	while (fscanf(books, "%s %d", temp1, &temp2) != EOF) {
		if (strcmp(temp1, book_name) == 0) {
			found = 1;
			if (temp2 <= 0) {
				write(*newsock, "Book not available\n", 19);
				fclose(books); fclose(temp); return 1;
			}
			temp2--;
		}
		fprintf(temp, "%s %d\n", temp1, temp2);
	}
	lock.l_type = F_UNLCK; fcntl(fd, F_SETLK, &lock);
	fclose(books); fclose(temp);
	if (found) {
		remove("books.txt"); rename("temp.txt", "books.txt");
		FILE *trans = fopen("trans.txt", "a");
		if (!trans) { perror("Error opening trans.txt"); return -1; }
		struct flock lock1 = {F_WRLCK, SEEK_SET, 0, 0, getpid()};
		int fd1 = fileno(trans);
		fcntl(fd1, F_SETLKW, &lock1);
		fprintf(trans, "%s %s\n", username, book_name);
		lock1.l_type = F_UNLCK; fcntl(fd1, F_SETLK, &lock1); fclose(trans);
		write(*newsock, "Book borrowed\n", 14);
	} else {
		write(*newsock, "Book not found\n", 15);
	}
	return 1;
}

// Return a book
int return_book(int *newsock, char *buffer, int ret) {
	char book_name[MAX_NAME_LEN];
	char username[MAX_NAME_LEN];
	memset(buffer, 0, BUFFER_SIZE);
	ret = read(*newsock, buffer, BUFFER_SIZE - 1);
	if (ret < 0) { perror("Error reading from socket"); return -1; }
	buffer[ret] = '\0';
	strncpy(username, buffer, MAX_NAME_LEN);
	memset(buffer, 0, BUFFER_SIZE);
	ret = read(*newsock, buffer, BUFFER_SIZE - 1);
	if (ret < 0) { perror("Error reading from socket"); return -1; }
	buffer[ret] = '\0';
	strncpy(book_name, buffer, MAX_NAME_LEN);
	FILE *books = fopen("books.txt", "r");
	FILE *temp = fopen("temp.txt", "w");
	if (!books || !temp) {
		perror("Error opening file");
		write(*newsock, "Error: Could not open books.txt", 31);
		if (books) fclose(books);
		if (temp) fclose(temp);
		return -1;
	}
	struct flock lock = {F_WRLCK, SEEK_SET, 0, 0, getpid()};
	int fd = fileno(books);
	fcntl(fd, F_SETLKW, &lock);
	char temp1[MAX_NAME_LEN];
	int temp2, found = 0;
	while (fscanf(books, "%s %d", temp1, &temp2) != EOF) {
		if (strcmp(temp1, book_name) == 0) {
			found = 1;
			temp2++;
		}
		fprintf(temp, "%s %d\n", temp1, temp2);
	}
	lock.l_type = F_UNLCK; fcntl(fd, F_SETLK, &lock);
	fclose(books); fclose(temp);
	if (found) {
		remove("books.txt"); rename("temp.txt", "books.txt");
	}
	FILE *trans = fopen("trans.txt", "r");
	FILE *tempfile = fopen("tempfile.txt", "w");
	if (!trans || !tempfile) { perror("Error opening file"); if (trans) fclose(trans); if (tempfile) fclose(tempfile); return -1; }
	char trans_user[MAX_NAME_LEN], trans_book[MAX_NAME_LEN];
	while (fscanf(trans, "%s %s", trans_user, trans_book) != EOF) {
		if (!(strcmp(trans_user, username) == 0 && strcmp(trans_book, book_name) == 0)) {
			fprintf(tempfile, "%s %s\n", trans_user, trans_book);
		}
	}
	fclose(trans); fclose(tempfile);
	remove("trans.txt"); rename("tempfile.txt", "trans.txt");
	write(*newsock, "Book returned\n", 14);
	return 1;
}

// View all transactions
int view_transactions(int *newsock, char *buffer, int ret) {
	FILE *trans = fopen("trans.txt", "r");
	if (!trans) {
		perror("Error opening trans.txt");
		write(*newsock, "Error: Could not open trans.txt", 31);
		return -1;
	}
	struct flock lock = {F_WRLCK, SEEK_SET, 0, 0, getpid()};
	int fd = fileno(trans);
	fcntl(fd, F_SETLKW, &lock);
	char temp1[MAX_NAME_LEN], temp2[MAX_NAME_LEN];
	while (fscanf(trans, "%s %s", temp1, temp2) != EOF) {
		write(*newsock, temp1, strlen(temp1));
		write(*newsock, " - ", 3);
		write(*newsock, temp2, strlen(temp2));
		write(*newsock, "\n", 1);
	}
	lock.l_type = F_UNLCK; fcntl(fd, F_SETLK, &lock);
	fclose(trans);
	write(*newsock, "End of file", 11);
	return 1;
}
