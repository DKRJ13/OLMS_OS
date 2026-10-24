#include "transaction.h"
#include "utils.h"

// Borrow a book
int borrow_book(int *newsock, char *buffer, int ret) {
	char book_name[MAX_NAME_LEN];
	char username[MAX_NAME_LEN];
	memset(buffer, 0, BUFFER_SIZE);
	ret = safe_read(*newsock, buffer, BUFFER_SIZE - 1);
	if (ret <= 0) { perror("Error reading from socket"); return -1; }
	buffer[ret] = '\0';
	strncpy(username, buffer, MAX_NAME_LEN - 1);
	username[MAX_NAME_LEN - 1] = '\0';

	memset(buffer, 0, BUFFER_SIZE);
	ret = safe_read(*newsock, buffer, BUFFER_SIZE - 1);
	if (ret <= 0) { perror("Error reading from socket"); return -1; }
	buffer[ret] = '\0';
	strncpy(book_name, buffer, MAX_NAME_LEN - 1);
	book_name[MAX_NAME_LEN - 1] = '\0';

	FILE *books = fopen("books.txt", "r+");
	if (!books) {
		perror("Error opening books.txt");
		safe_write(*newsock, "Error: Could not open books.txt", 31);
		return -1;
	}
	lock_file(books, F_WRLCK);

	FILE *temp = fopen("temp_books.txt", "w+");
	if (!temp) {
		perror("Error opening temp_books.txt");
		unlock_file(books);
		fclose(books);
		safe_write(*newsock, "Error: Could not open temp file", 31);
		return -1;
	}

	char temp1[MAX_NAME_LEN];
	int temp2, found = 0;
	while (fscanf(books, "%99s %d", temp1, &temp2) == 2) {
		if (strcmp(temp1, book_name) == 0) {
			found = 1;
			if (temp2 <= 0) {
				fclose(temp);
				remove("temp_books.txt");
				unlock_file(books);
				fclose(books);
				safe_write(*newsock, "Book not available\n", 19);
				return 1;
			}
			temp2--;
		}
		fprintf(temp, "%s %d\n", temp1, temp2);
	}

	if (found) {
		apply_temp_file(books, temp, "temp_books.txt");
		unlock_file(books);
		fclose(books);

		FILE *trans = fopen("trans.txt", "a+");
		if (!trans) { perror("Error opening trans.txt"); return -1; }
		lock_file(trans, F_WRLCK);
		fseek(trans, 0, SEEK_END);
		fprintf(trans, "%s %s\n", username, book_name);
		unlock_file(trans);
		fclose(trans);

		safe_write(*newsock, "Book borrowed\n", 14);
	} else {
		fclose(temp);
		remove("temp_books.txt");
		unlock_file(books);
		fclose(books);
		safe_write(*newsock, "Book not found\n", 15);
	}
	return 1;
}

// Return a book
int return_book(int *newsock, char *buffer, int ret) {
	char book_name[MAX_NAME_LEN];
	char username[MAX_NAME_LEN];
	memset(buffer, 0, BUFFER_SIZE);
	ret = safe_read(*newsock, buffer, BUFFER_SIZE - 1);
	if (ret <= 0) { perror("Error reading from socket"); return -1; }
	buffer[ret] = '\0';
	strncpy(username, buffer, MAX_NAME_LEN - 1);
	username[MAX_NAME_LEN - 1] = '\0';

	memset(buffer, 0, BUFFER_SIZE);
	ret = safe_read(*newsock, buffer, BUFFER_SIZE - 1);
	if (ret <= 0) { perror("Error reading from socket"); return -1; }
	buffer[ret] = '\0';
	strncpy(book_name, buffer, MAX_NAME_LEN - 1);
	book_name[MAX_NAME_LEN - 1] = '\0';

	// First check and remove matching transaction from trans.txt
	FILE *trans = fopen("trans.txt", "r+");
	if (!trans) {
		perror("Error opening trans.txt");
		safe_write(*newsock, "Error: Could not open trans.txt", 31);
		return -1;
	}
	lock_file(trans, F_WRLCK);

	FILE *tempfile = fopen("temp_trans.txt", "w+");
	if (!tempfile) {
		perror("Error opening temp_trans.txt");
		unlock_file(trans);
		fclose(trans);
		return -1;
	}

	char trans_user[MAX_NAME_LEN], trans_book[MAX_NAME_LEN];
	int borrowed_found = 0;
	while (fscanf(trans, "%99s %99s", trans_user, trans_book) == 2) {
		if (!borrowed_found && strcmp(trans_user, username) == 0 && strcmp(trans_book, book_name) == 0) {
			borrowed_found = 1;
			continue; // Remove only one matching borrow record
		}
		fprintf(tempfile, "%s %s\n", trans_user, trans_book);
	}

	if (!borrowed_found) {
		fclose(tempfile);
		remove("temp_trans.txt");
		unlock_file(trans);
		fclose(trans);
		safe_write(*newsock, "Book was not borrowed by this user\n", 35);
		return 1;
	}

	apply_temp_file(trans, tempfile, "temp_trans.txt");
	unlock_file(trans);
	fclose(trans);

	// Now increment stock in books.txt
	FILE *books = fopen("books.txt", "r+");
	if (!books) {
		perror("Error opening books.txt");
		safe_write(*newsock, "Error: Could not open books.txt", 31);
		return -1;
	}
	lock_file(books, F_WRLCK);

	FILE *temp = fopen("temp_books.txt", "w+");
	if (!temp) {
		perror("Error opening temp_books.txt");
		unlock_file(books);
		fclose(books);
		return -1;
	}

	char temp1[MAX_NAME_LEN];
	int temp2;
	while (fscanf(books, "%99s %d", temp1, &temp2) == 2) {
		if (strcmp(temp1, book_name) == 0) {
			temp2++;
		}
		fprintf(temp, "%s %d\n", temp1, temp2);
	}

	apply_temp_file(books, temp, "temp_books.txt");
	unlock_file(books);
	fclose(books);

	safe_write(*newsock, "Book returned\n", 14);
	return 1;
}

// View all transactions
int view_transactions(int *newsock, char *buffer, int ret) {
	(void)buffer;
	(void)ret;
	FILE *trans = fopen("trans.txt", "r");
	if (!trans) {
		perror("Error opening trans.txt");
		safe_write(*newsock, "Error: Could not open trans.txt", 31);
		return -1;
	}
	lock_file(trans, F_RDLCK);

	char temp1[MAX_NAME_LEN], temp2[MAX_NAME_LEN];
	char linebuf[256];
	while (fscanf(trans, "%99s %99s", temp1, temp2) == 2) {
		snprintf(linebuf, sizeof(linebuf), "%s - %s\n", temp1, temp2);
		safe_write(*newsock, linebuf, strlen(linebuf));
	}

	unlock_file(trans);
	fclose(trans);
	safe_write(*newsock, "End of file", 11);
	return 1;
}
