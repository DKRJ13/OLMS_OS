#ifndef TRANSACTION_H
#define TRANSACTION_H
#include "../UTILS/common.h"

int borrow_book(int *newsock, char *buffer, int ret);
int return_book(int *newsock, char *buffer, int ret);
int view_transactions(int *newsock, char *buffer, int ret);

#endif // TRANSACTION_H
