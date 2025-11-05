#ifndef UTILS_H
#define UTILS_H
#include "common.h"

void lock_file(FILE *file, int type);
void unlock_file(FILE *file);
ssize_t safe_read(int fd, void *buf, size_t count);
ssize_t safe_write(int fd, const void *buf, size_t count);

#endif // UTILS_H
