#include "utils.h"

// Process-wide reader-writer lock to synchronize threads within the server process,
// complementing OS-level fcntl() record locks across processes.
static pthread_rwlock_t db_rwlock = PTHREAD_RWLOCK_INITIALIZER;

void lock_file(FILE *file, int type) {
	if (!file) return;

	if (type == F_RDLCK) {
		pthread_rwlock_rdlock(&db_rwlock);
	} else {
		pthread_rwlock_wrlock(&db_rwlock);
	}

	int fd = fileno(file);
	struct flock lock;
	memset(&lock, 0, sizeof(lock));
	lock.l_type = type;
	lock.l_whence = SEEK_SET;
	lock.l_start = 0;
	lock.l_len = 0;
	lock.l_pid = getpid();

	if (fcntl(fd, F_SETLKW, &lock) == -1) {
		perror("Error acquiring file lock");
	}

	fflush(file);
	clearerr(file);
	fseek(file, 0, SEEK_SET);
}

void unlock_file(FILE *file) {
	if (!file) return;

	fflush(file);

	int fd = fileno(file);
	struct flock lock;
	memset(&lock, 0, sizeof(lock));
	lock.l_type = F_UNLCK;
	lock.l_whence = SEEK_SET;
	lock.l_start = 0;
	lock.l_len = 0;
	lock.l_pid = getpid();

	if (fcntl(fd, F_SETLK, &lock) == -1) {
		perror("Error releasing file lock");
	}

	pthread_rwlock_unlock(&db_rwlock);
}

void apply_temp_file(FILE *dest, FILE *temp, const char *temp_name) {
	fflush(temp);
	rewind(temp);
	rewind(dest);
	if (ftruncate(fileno(dest), 0) == -1) {
		perror("Error truncating destination file");
	}
	char buf[BUFFER_SIZE];
	size_t n;
	while ((n = fread(buf, 1, sizeof(buf), temp)) > 0) {
		fwrite(buf, 1, n, dest);
	}
	fflush(dest);
	fclose(temp);
	remove(temp_name);
}

ssize_t safe_read(int fd, void *buf, size_t count) {
	ssize_t n;
	do {
		n = read(fd, buf, count);
	} while (n < 0 && errno == EINTR);
	return n;
}

ssize_t safe_write(int fd, const void *buf, size_t count) {
	size_t total = 0;
	const char *ptr = (const char *)buf;
	while (total < count) {
		ssize_t n = write(fd, ptr + total, count - total);
		if (n < 0) {
			if (errno == EINTR) continue;
			return -1;
		}
		total += (size_t)n;
	}
	return (ssize_t)total;
}
