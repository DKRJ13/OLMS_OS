#include "book.h"
#include "utils.h"

// Add a new book
int add_book(int *newsock, char *buffer, int ret) {
	char book_name[MAX_NAME_LEN];
	int stock;
	memset(buffer, 0, BUFFER_SIZE);
	ret = safe_read(*newsock, buffer, BUFFER_SIZE - 1);
	if (ret <= 0) { perror("Error reading from socket"); return -1; }
	buffer[ret] = '\0';
	strncpy(book_name, buffer, MAX_NAME_LEN - 1);
	book_name[MAX_NAME_LEN - 1] = '\0';

	memset(buffer, 0, BUFFER_SIZE);
	ret = safe_read(*newsock, buffer, BUFFER_SIZE - 1);
	if (ret <= 0) { perror("Error reading from socket"); return -1; }
	buffer[ret] = '\0';
	stock = atoi(buffer);
	if (stock < 0) {
		safe_write(*newsock, "Invalid stock count\n", 20);
		return 1;
	}

	FILE *books = fopen("books.txt", "a+");
	if (!books) {
		perror("Error opening books.txt");
		safe_write(*newsock, "Error: Could not open books.txt", 31);
		return -1;
	}
	lock_file(books, F_WRLCK);

	char temp_name[MAX_NAME_LEN];
	int temp_stock;
	int exists = 0;
	while (fscanf(books, "%99s %d", temp_name, &temp_stock) == 2) {
		if (strcmp(temp_name, book_name) == 0) {
			exists = 1;
			break;
		}
	}
	if (exists) {
		unlock_file(books);
		fclose(books);
		safe_write(*newsock, "Book already exists\n", 20);
		return 1;
	}

	fseek(books, 0, SEEK_END);
	fprintf(books, "%s %d\n", book_name, stock);
	unlock_file(books);
	fclose(books);
	safe_write(*newsock, "Book added\n", 11);
	return 1;
}

// Search for a book
int search_book(int *newsock, char *buffer, int ret) {
	char book_name[MAX_NAME_LEN];
	memset(buffer, 0, BUFFER_SIZE);
	ret = safe_read(*newsock, buffer, BUFFER_SIZE - 1);
	if (ret <= 0) { perror("Error reading from socket"); return -1; }
	buffer[ret] = '\0';
	strncpy(book_name, buffer, MAX_NAME_LEN - 1);
	book_name[MAX_NAME_LEN - 1] = '\0';

	FILE *books = fopen("books.txt", "r");
	if (!books) {
		perror("Error opening books.txt");
		safe_write(*newsock, "Error: Could not open books.txt", 31);
		return -1;
	}
	lock_file(books, F_RDLCK);

	char temp[MAX_NAME_LEN];
	int stock = 0, found = 0;
	while (fscanf(books, "%99s %d", temp, &stock) == 2) {
		if (strcmp(temp, book_name) == 0) {
			found = 1;
			break;
		}
	}
	unlock_file(books);
	fclose(books);

	if (found) safe_write(*newsock, "Book found\n", 11);
	else safe_write(*newsock, "Book not found\n", 15);
	return 1;
}

// Delete a book
int delete_book(int *newsock, char *buffer, int ret) {
	char book_name[MAX_NAME_LEN];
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
		return -1;
	}

	char temp1[MAX_NAME_LEN];
	int temp2, found = 0;
	while (fscanf(books, "%99s %d", temp1, &temp2) == 2) {
		if (strcmp(temp1, book_name) == 0) {
			found = 1;
			continue;
		}
		fprintf(temp, "%s %d\n", temp1, temp2);
	}

	apply_temp_file(books, temp, "temp_books.txt");
	unlock_file(books);
	fclose(books);

	if (found) safe_write(*newsock, "Book deleted\n", 13);
	else safe_write(*newsock, "Book not found\n", 15);
	return 1;
}

// Update stock for a book
int update_stock(int *newsock, char *buffer, int ret) {
	char book_name[MAX_NAME_LEN];
	int stock;
	memset(buffer, 0, BUFFER_SIZE);
	ret = safe_read(*newsock, buffer, BUFFER_SIZE - 1);
	if (ret <= 0) { perror("Error reading from socket"); return -1; }
	buffer[ret] = '\0';
	strncpy(book_name, buffer, MAX_NAME_LEN - 1);
	book_name[MAX_NAME_LEN - 1] = '\0';

	memset(buffer, 0, BUFFER_SIZE);
	ret = safe_read(*newsock, buffer, BUFFER_SIZE - 1);
	if (ret <= 0) { perror("Error reading from socket"); return -1; }
	buffer[ret] = '\0';
	stock = atoi(buffer);
	if (stock < 0) {
		safe_write(*newsock, "Invalid stock count\n", 20);
		return 1;
	}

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
	int temp3, found = 0;
	while (fscanf(books, "%99s %d", temp1, &temp3) == 2) {
		if (strcmp(temp1, book_name) == 0) {
			found = 1;
			fprintf(temp, "%s %d\n", temp1, stock);
		} else {
			fprintf(temp, "%s %d\n", temp1, temp3);
		}
	}

	apply_temp_file(books, temp, "temp_books.txt");
	unlock_file(books);
	fclose(books);

	if (found) safe_write(*newsock, "Stock updated\n", 14);
	else safe_write(*newsock, "Book not found\n", 15);
	return 1;
}

// View all books (member)
int view_books(int *newsock, char *buffer, int ret) {
	(void)buffer;
	(void)ret;
	FILE *books = fopen("books.txt", "r");
	if (!books) {
		perror("Error opening books.txt");
		safe_write(*newsock, "Error: Could not open books.txt", 31);
		return -1;
	}
	lock_file(books, F_RDLCK);

	char temp1[MAX_NAME_LEN];
	int temp3;
	char tempbuf[128];
	while (fscanf(books, "%99s %d", temp1, &temp3) == 2) {
		snprintf(tempbuf, sizeof(tempbuf), "%s - %d\n", temp1, temp3);
		safe_write(*newsock, tempbuf, strlen(tempbuf));
	}

	unlock_file(books);
	fclose(books);
	safe_write(*newsock, "End of file", 11);
	return 1;
}

// View all books (admin, with stock)
int admin_view_books(int *newsock, char *buffer, int ret) {
	return view_books(newsock, buffer, ret);
}
