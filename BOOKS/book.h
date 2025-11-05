#ifndef BOOK_H
#define BOOK_H
#include "../UTILS/common.h"

int add_book(int *newsock, char *buffer, int ret);
int search_book(int *newsock, char *buffer, int ret);
int delete_book(int *newsock, char *buffer, int ret);
int update_stock(int *newsock, char *buffer, int ret);
int view_books(int *newsock, char *buffer, int ret);
int admin_view_books(int *newsock, char *buffer, int ret);

#endif // BOOK_H
