#include "user.h"
#include "../UTILS/utils.h"


// Registers a new user and adds to members.txt and users.txt
int register_user(int *newsock, char *buffer, int ret) {
	char username[MAX_NAME_LEN];
	char password[MAX_PASS_LEN];
	memset(buffer, 0, BUFFER_SIZE);
	ret = read(*newsock, buffer, BUFFER_SIZE - 1);
	if (ret < 0) { perror("Error reading from socket"); return -1; }
	buffer[ret] = '\0';
	strncpy(username, buffer, MAX_NAME_LEN);
	memset(buffer, 0, BUFFER_SIZE);
	ret = read(*newsock, buffer, BUFFER_SIZE - 1);
	if (ret < 0) { perror("Error reading from socket"); return -1; }
	buffer[ret] = '\0';
	strncpy(password, buffer, MAX_PASS_LEN);
	FILE *users = fopen("users.txt", "a+");
	if (!users) {
		perror("Error opening users.txt");
		write(*newsock, "Error: Could not open users.txt", 31);
		return -1;
	}
	struct flock lock = {F_WRLCK, SEEK_SET, 0, 0, getpid()};
	int fd = fileno(users);
	fcntl(fd, F_SETLKW, &lock);
	// Check if user exists in members.txt
	FILE *members = fopen("members.txt", "r");
	int found = 0;
	if (members) {
		char temp[MAX_NAME_LEN];
		while (fscanf(members, "%s", temp) != EOF) {
			if (strcmp(temp, username) == 0) { found = 1; break; }
		}
		fclose(members);
	}
	if (found) {
		write(*newsock, "User already exists", 20);
		lock.l_type = F_UNLCK; fcntl(fd, F_SETLK, &lock); fclose(users); return 1;
	}
	fprintf(users, "%s %s\n", username, password);
	lock.l_type = F_UNLCK; fcntl(fd, F_SETLK, &lock); fclose(users);
	// Add to members.txt
	FILE *members2 = fopen("members.txt", "a");
	if (!members2) { perror("Error opening members.txt"); return -1; }
	struct flock lock1 = {F_WRLCK, SEEK_SET, 0, 0, getpid()};
	int fd1 = fileno(members2);
	fcntl(fd1, F_SETLKW, &lock1);
	fprintf(members2, "%s\n", username);
	lock1.l_type = F_UNLCK; fcntl(fd1, F_SETLK, &lock1); fclose(members2);
	write(*newsock, "Registered", 10);
	return 1;
}

// User login
int login_user(int *newsock, char *buffer, int ret) {
	char username[MAX_NAME_LEN];
	char password[MAX_PASS_LEN];
	memset(buffer, 0, BUFFER_SIZE);
	ret = read(*newsock, buffer, BUFFER_SIZE - 1);
	if (ret < 0) { perror("Error reading from socket"); return -1; }
	buffer[ret] = '\0';
	strncpy(username, buffer, MAX_NAME_LEN);
	memset(buffer, 0, BUFFER_SIZE);
	ret = read(*newsock, buffer, BUFFER_SIZE - 1);
	if (ret < 0) { perror("Error reading from socket"); return -1; }
	buffer[ret] = '\0';
	strncpy(password, buffer, MAX_PASS_LEN);
	FILE *users = fopen("users.txt", "r");
	if (!users) {
		perror("Error opening users.txt");
		write(*newsock, "Error: Could not open users.txt", 31);
		return -1;
	}
	struct flock lock = {F_WRLCK, SEEK_SET, 0, 0, getpid()};
	int fd = fileno(users);
	fcntl(fd, F_SETLKW, &lock);
	char line[MAX_LINE_LEN];
	int found = 0;
	while (fgets(line, sizeof(line), users)) {
		char *space = strchr(line, ' ');
		if (!space) continue;
		*space = '\0';
		char *name = line;
		char *pass = space + 1;
		size_t len = strlen(pass);
		if (len > 0 && pass[len - 1] == '\n') pass[len - 1] = '\0';
		if (strcmp(name, username) == 0 && strcmp(pass, password) == 0) { found = 1; break; }
	}
	lock.l_type = F_UNLCK; fcntl(fd, F_SETLK, &lock); fclose(users);
	if (found) write(*newsock, "Login successful", 17);
	else write(*newsock, "Login failed", 13);
	return 1;
}

// Forgot password: update password for a user
int forgot_password(int *newsock, char *buffer, int ret) {
	char username[MAX_NAME_LEN];
	memset(buffer, 0, BUFFER_SIZE);
	ret = read(*newsock, buffer, BUFFER_SIZE - 1);
	if (ret < 0) { perror("Error reading from socket"); return -1; }
	buffer[ret] = '\0';
	strncpy(username, buffer, MAX_NAME_LEN);
	FILE *users = fopen("users.txt", "r");
	if (!users) {
		perror("Error opening users.txt");
		write(*newsock, "Error: Could not open users.txt", 31);
		return -1;
	}
	struct flock lock = {F_WRLCK, SEEK_SET, 0, 0, getpid()};
	int fd = fileno(users);
	fcntl(fd, F_SETLKW, &lock);
	FILE *tempfile = fopen("tempfile.txt", "w");
	if (!tempfile) { perror("Error opening tempfile.txt"); fclose(users); return -1; }
	struct flock lock1 = {F_WRLCK, SEEK_SET, 0, 0, getpid()};
	int fd1 = fileno(tempfile);
	fcntl(fd1, F_SETLKW, &lock1);
	char temp1[MAX_NAME_LEN], temp2[MAX_PASS_LEN];
	int username_found = 0;
	while (fscanf(users, "%s %s", temp1, temp2) != EOF) {
		if (strcmp(temp1, username) == 0) {
			username_found = 1;
			write(*newsock, "Username found", 14);
		} else {
			fprintf(tempfile, "%s %s\n", temp1, temp2);
		}
	}
	if (!username_found) {
		write(*newsock, "Username not found", 18);
		lock1.l_type = F_UNLCK; fcntl(fd1, F_SETLK, &lock1);
		lock.l_type = F_UNLCK; fcntl(fd, F_SETLK, &lock);
		fclose(users); fclose(tempfile);
		return -1;
	}
	char new_password[MAX_PASS_LEN];
	memset(buffer, 0, BUFFER_SIZE);
	ret = read(*newsock, buffer, BUFFER_SIZE - 1);
	if (ret < 0) { perror("Error reading from socket"); return -1; }
	buffer[ret] = '\0';
	strncpy(new_password, buffer, MAX_PASS_LEN);
	fprintf(tempfile, "%s %s\n", username, new_password);
	lock1.l_type = F_UNLCK; fcntl(fd1, F_SETLK, &lock1);
	lock.l_type = F_UNLCK; fcntl(fd, F_SETLK, &lock);
	fclose(users); fclose(tempfile);
	remove("users.txt"); rename("tempfile.txt", "users.txt");
	write(*newsock, "Password updated", 16);
	return 1;
}

// Add a new member (admin)
int add_member(int *newsock, char *buffer, int ret) {
	char username[MAX_NAME_LEN];
	char password[MAX_PASS_LEN];
	memset(buffer, 0, BUFFER_SIZE);
	ret = read(*newsock, buffer, BUFFER_SIZE - 1);
	if (ret < 0) { perror("Error reading from socket"); return -1; }
	buffer[ret] = '\0';
	strncpy(username, buffer, MAX_NAME_LEN);
	memset(buffer, 0, BUFFER_SIZE);
	ret = read(*newsock, buffer, BUFFER_SIZE - 1);
	if (ret < 0) { perror("Error reading from socket"); return -1; }
	buffer[ret] = '\0';
	strncpy(password, buffer, MAX_PASS_LEN);
	FILE *members = fopen("members.txt", "a+");
	if (!members) {
		perror("Error opening members.txt");
		write(*newsock, "Error: Could not open members.txt", 33);
		return -1;
	}
	struct flock lock = {F_WRLCK, SEEK_SET, 0, 0, getpid()};
	int fd = fileno(members);
	fcntl(fd, F_SETLKW, &lock);
	char temp[MAX_NAME_LEN];
	int found = 0;
	rewind(members);
	while (fscanf(members, "%s", temp) != EOF) {
		if (strcmp(temp, username) == 0) { found = 1; break; }
	}
	if (found) {
		write(*newsock, "Member already exists", 21);
		lock.l_type = F_UNLCK; fcntl(fd, F_SETLK, &lock); fclose(members); return 1;
	}
	fprintf(members, "%s\n", username);
	lock.l_type = F_UNLCK; fcntl(fd, F_SETLK, &lock); fclose(members);
	FILE *users = fopen("users.txt", "a");
	if (!users) { perror("Error opening users.txt"); return -1; }
	struct flock lock1 = {F_WRLCK, SEEK_SET, 0, 0, getpid()};
	int fd1 = fileno(users);
	fcntl(fd1, F_SETLKW, &lock1);
	fprintf(users, "%s %s\n", username, password);
	lock1.l_type = F_UNLCK; fcntl(fd1, F_SETLK, &lock1); fclose(users);
	write(*newsock, "Member added\n", 13);
	return 1;
}

// Delete a member (admin)
int delete_member(int *newsock, char *buffer, int ret) {
	char username[MAX_NAME_LEN];
	memset(buffer, 0, BUFFER_SIZE);
	ret = read(*newsock, buffer, BUFFER_SIZE - 1);
	if (ret < 0) { perror("Error reading from socket"); return -1; }
	buffer[ret] = '\0';
	strncpy(username, buffer, MAX_NAME_LEN);
	FILE *members = fopen("members.txt", "r");
	if (!members) {
		perror("Error opening members.txt");
		write(*newsock, "Error: Could not open members.txt", 33);
		return -1;
	}
	struct flock lock = {F_WRLCK, SEEK_SET, 0, 0, getpid()};
	int fd = fileno(members);
	fcntl(fd, F_SETLKW, &lock);
	FILE *temp = fopen("temp.txt", "w");
	if (!temp) { perror("Error opening temp.txt"); fclose(members); return -1; }
	struct flock lock1 = {F_WRLCK, SEEK_SET, 0, 0, getpid()};
	int fd1 = fileno(temp);
	fcntl(fd1, F_SETLKW, &lock1);
	char temp1[MAX_NAME_LEN];
	int found = 0;
	while (fscanf(members, "%s", temp1) != EOF) {
		if (strcmp(temp1, username) == 0) { found = 1; continue; }
		fprintf(temp, "%s\n", temp1);
	}
	lock1.l_type = F_UNLCK; fcntl(fd1, F_SETLK, &lock1);
	lock.l_type = F_UNLCK; fcntl(fd, F_SETLK, &lock);
	fclose(members); fclose(temp);
	remove("members.txt"); rename("temp.txt", "members.txt");
	if (found) write(*newsock, "Member deleted\n", 15);
	else write(*newsock, "Member not found\n", 17);
	// Delete from users.txt
	FILE *users = fopen("users.txt", "r");
	if (!users) { perror("Error opening users.txt"); return -1; }
	struct flock lock2 = {F_WRLCK, SEEK_SET, 0, 0, getpid()};
	int fd2 = fileno(users);
	fcntl(fd2, F_SETLKW, &lock2);
	FILE *tempfile = fopen("tempfile.txt", "w");
	if (!tempfile) { perror("Error opening tempfile.txt"); fclose(users); return -1; }
	struct flock lock3 = {F_WRLCK, SEEK_SET, 0, 0, getpid()};
	int fd3 = fileno(tempfile);
	fcntl(fd3, F_SETLKW, &lock3);
	char temp2[MAX_NAME_LEN], temp3[MAX_PASS_LEN];
	int found1 = 0;
	while (fscanf(users, "%s %s", temp2, temp3) != EOF) {
		if (strcmp(temp2, username) == 0) { found1 = 1; continue; }
		fprintf(tempfile, "%s %s\n", temp2, temp3);
	}
	lock3.l_type = F_UNLCK; fcntl(fd3, F_SETLK, &lock3);
	lock2.l_type = F_UNLCK; fcntl(fd2, F_SETLK, &lock2);
	fclose(users); fclose(tempfile);
	remove("users.txt"); rename("tempfile.txt", "users.txt");
	if (found1) write(*newsock, "User deleted\n", 13);
	else write(*newsock, "User not found\n", 15);
	return 1;
}

// Update member info (dummy, as original code is incomplete)
int update_member(int *newsock, char *buffer, int ret) {
	// This function can be implemented as needed
	write(*newsock, "Update member not implemented\n", 29);
	return 1;
}

// View all members
int view_members(int *newsock, char *buffer, int ret) {
	FILE *members = fopen("members.txt", "r");
	if (!members) {
		perror("Error opening members.txt");
		write(*newsock, "Error: Could not open members.txt", 33);
		return -1;
	}
	struct flock lock = {F_WRLCK, SEEK_SET, 0, 0, getpid()};
	int fd = fileno(members);
	fcntl(fd, F_SETLKW, &lock);
	char temp1[MAX_NAME_LEN];
	while (fscanf(members, "%s", temp1) != EOF) {
		write(*newsock, temp1, strlen(temp1));
		write(*newsock, "\n", 1);
	}
	lock.l_type = F_UNLCK; fcntl(fd, F_SETLK, &lock);
	fclose(members);
	write(*newsock, "End of file", 11);
	return 1;
}
