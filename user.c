#include "user.h"
#include "utils.h"

// Registers a new user and adds to members.txt and users.txt
int register_user(int *newsock, char *buffer, int ret) {
	char username[MAX_NAME_LEN];
	char password[MAX_PASS_LEN];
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
	strncpy(password, buffer, MAX_PASS_LEN - 1);
	password[MAX_PASS_LEN - 1] = '\0';

	FILE *users = fopen("users.txt", "a+");
	if (!users) {
		perror("Error opening users.txt");
		safe_write(*newsock, "Error: Could not open users.txt", 31);
		return -1;
	}
	lock_file(users, F_WRLCK);

	char temp_user[MAX_NAME_LEN], temp_pass[MAX_PASS_LEN];
	int found = 0;
	while (fscanf(users, "%99s %99s", temp_user, temp_pass) == 2) {
		if (strcmp(temp_user, username) == 0) {
			found = 1;
			break;
		}
	}
	if (found) {
		unlock_file(users);
		fclose(users);
		safe_write(*newsock, "User already exists", 19);
		return 1;
	}

	fseek(users, 0, SEEK_END);
	fprintf(users, "%s %s\n", username, password);
	unlock_file(users);
	fclose(users);

	// Add to members.txt
	FILE *members2 = fopen("members.txt", "a+");
	if (!members2) { perror("Error opening members.txt"); return -1; }
	lock_file(members2, F_WRLCK);
	fseek(members2, 0, SEEK_END);
	fprintf(members2, "%s\n", username);
	unlock_file(members2);
	fclose(members2);

	safe_write(*newsock, "Registered", 10);
	return 1;
}

// User login
int login_user(int *newsock, char *buffer, int ret) {
	char username[MAX_NAME_LEN];
	char password[MAX_PASS_LEN];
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
	strncpy(password, buffer, MAX_PASS_LEN - 1);
	password[MAX_PASS_LEN - 1] = '\0';

	FILE *users = fopen("users.txt", "r");
	if (!users) {
		perror("Error opening users.txt");
		safe_write(*newsock, "Error: Could not open users.txt", 31);
		return -1;
	}
	lock_file(users, F_RDLCK);

	char line[MAX_LINE_LEN];
	int found = 0;
	while (fgets(line, sizeof(line), users)) {
		char *space = strchr(line, ' ');
		if (!space) continue;
		*space = '\0';
		char *name = line;
		char *pass = space + 1;
		size_t len = strlen(pass);
		while (len > 0 && (pass[len - 1] == '\n' || pass[len - 1] == '\r')) {
			pass[--len] = '\0';
		}
		if (strcmp(name, username) == 0 && strcmp(pass, password) == 0) {
			found = 1;
			break;
		}
	}
	unlock_file(users);
	fclose(users);

	if (found) safe_write(*newsock, "Login successful", 16);
	else safe_write(*newsock, "Login failed", 12);
	return found ? 1 : 0;
}

// Forgot password: update password for a user
int forgot_password(int *newsock, char *buffer, int ret) {
	char username[MAX_NAME_LEN];
	memset(buffer, 0, BUFFER_SIZE);
	ret = safe_read(*newsock, buffer, BUFFER_SIZE - 1);
	if (ret <= 0) { perror("Error reading from socket"); return -1; }
	buffer[ret] = '\0';
	strncpy(username, buffer, MAX_NAME_LEN - 1);
	username[MAX_NAME_LEN - 1] = '\0';

	FILE *users = fopen("users.txt", "r");
	if (!users) {
		perror("Error opening users.txt");
		safe_write(*newsock, "Error: Could not open users.txt", 31);
		return -1;
	}
	lock_file(users, F_RDLCK);

	char temp1[MAX_NAME_LEN], temp2[MAX_PASS_LEN];
	int username_found = 0;
	while (fscanf(users, "%99s %99s", temp1, temp2) == 2) {
		if (strcmp(temp1, username) == 0) {
			username_found = 1;
			break;
		}
	}
	unlock_file(users);
	fclose(users);

	if (!username_found) {
		safe_write(*newsock, "Username not found", 18);
		return -1;
	}

	safe_write(*newsock, "Username found", 14);

	char new_password[MAX_PASS_LEN];
	memset(buffer, 0, BUFFER_SIZE);
	ret = safe_read(*newsock, buffer, BUFFER_SIZE - 1);
	if (ret <= 0) { perror("Error reading from socket"); return -1; }
	buffer[ret] = '\0';
	strncpy(new_password, buffer, MAX_PASS_LEN - 1);
	new_password[MAX_PASS_LEN - 1] = '\0';

	users = fopen("users.txt", "r+");
	if (!users) { perror("Error opening users.txt"); return -1; }
	lock_file(users, F_WRLCK);

	FILE *tempfile = fopen("temp_users.txt", "w+");
	if (!tempfile) {
		perror("Error opening temp_users.txt");
		unlock_file(users);
		fclose(users);
		return -1;
	}

	while (fscanf(users, "%99s %99s", temp1, temp2) == 2) {
		if (strcmp(temp1, username) == 0) {
			fprintf(tempfile, "%s %s\n", username, new_password);
		} else {
			fprintf(tempfile, "%s %s\n", temp1, temp2);
		}
	}

	apply_temp_file(users, tempfile, "temp_users.txt");
	unlock_file(users);
	fclose(users);

	safe_write(*newsock, "Password updated", 16);
	return 1;
}

// Add a new member (admin)
int add_member(int *newsock, char *buffer, int ret) {
	char username[MAX_NAME_LEN];
	char password[MAX_PASS_LEN];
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
	strncpy(password, buffer, MAX_PASS_LEN - 1);
	password[MAX_PASS_LEN - 1] = '\0';

	FILE *members = fopen("members.txt", "a+");
	if (!members) {
		perror("Error opening members.txt");
		safe_write(*newsock, "Error: Could not open members.txt", 33);
		return -1;
	}
	lock_file(members, F_WRLCK);

	char temp[MAX_NAME_LEN];
	int found = 0;
	while (fscanf(members, "%99s", temp) == 1) {
		if (strcmp(temp, username) == 0) {
			found = 1;
			break;
		}
	}
	if (found) {
		unlock_file(members);
		fclose(members);
		safe_write(*newsock, "Member already exists", 21);
		return 1;
	}

	fseek(members, 0, SEEK_END);
	fprintf(members, "%s\n", username);
	unlock_file(members);
	fclose(members);

	FILE *users = fopen("users.txt", "a+");
	if (!users) { perror("Error opening users.txt"); return -1; }
	lock_file(users, F_WRLCK);
	fseek(users, 0, SEEK_END);
	fprintf(users, "%s %s\n", username, password);
	unlock_file(users);
	fclose(users);

	safe_write(*newsock, "Member added\n", 13);
	return 1;
}

// Delete a member (admin)
int delete_member(int *newsock, char *buffer, int ret) {
	char username[MAX_NAME_LEN];
	memset(buffer, 0, BUFFER_SIZE);
	ret = safe_read(*newsock, buffer, BUFFER_SIZE - 1);
	if (ret <= 0) { perror("Error reading from socket"); return -1; }
	buffer[ret] = '\0';
	strncpy(username, buffer, MAX_NAME_LEN - 1);
	username[MAX_NAME_LEN - 1] = '\0';

	FILE *members = fopen("members.txt", "r+");
	if (!members) {
		perror("Error opening members.txt");
		safe_write(*newsock, "Error: Could not open members.txt", 33);
		return -1;
	}
	lock_file(members, F_WRLCK);

	FILE *temp = fopen("temp_members.txt", "w+");
	if (!temp) {
		perror("Error opening temp_members.txt");
		unlock_file(members);
		fclose(members);
		return -1;
	}

	char temp1[MAX_NAME_LEN];
	int found = 0;
	while (fscanf(members, "%99s", temp1) == 1) {
		if (strcmp(temp1, username) == 0) {
			found = 1;
			continue;
		}
		fprintf(temp, "%s\n", temp1);
	}

	apply_temp_file(members, temp, "temp_members.txt");
	unlock_file(members);
	fclose(members);

	// Delete from users.txt
	FILE *users = fopen("users.txt", "r+");
	if (!users) { perror("Error opening users.txt"); return -1; }
	lock_file(users, F_WRLCK);

	FILE *tempfile = fopen("temp_users.txt", "w+");
	if (!tempfile) {
		perror("Error opening temp_users.txt");
		unlock_file(users);
		fclose(users);
		return -1;
	}

	char temp2[MAX_NAME_LEN], temp3[MAX_PASS_LEN];
	int found1 = 0;
	while (fscanf(users, "%99s %99s", temp2, temp3) == 2) {
		if (strcmp(temp2, username) == 0) {
			found1 = 1;
			continue;
		}
		fprintf(tempfile, "%s %s\n", temp2, temp3);
	}

	apply_temp_file(users, tempfile, "temp_users.txt");
	unlock_file(users);
	fclose(users);

	if (found || found1) safe_write(*newsock, "Member deleted\n", 15);
	else safe_write(*newsock, "Member not found\n", 17);
	return 1;
}

// Update member info (admin updates a member's password)
int update_member(int *newsock, char *buffer, int ret) {
	char username[MAX_NAME_LEN];
	char new_password[MAX_PASS_LEN];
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
	strncpy(new_password, buffer, MAX_PASS_LEN - 1);
	new_password[MAX_PASS_LEN - 1] = '\0';

	FILE *users = fopen("users.txt", "r+");
	if (!users) {
		perror("Error opening users.txt");
		safe_write(*newsock, "Error: Could not open users.txt", 31);
		return -1;
	}
	lock_file(users, F_WRLCK);

	FILE *tempfile = fopen("temp_users.txt", "w+");
	if (!tempfile) {
		perror("Error opening temp_users.txt");
		unlock_file(users);
		fclose(users);
		return -1;
	}

	char temp1[MAX_NAME_LEN], temp2[MAX_PASS_LEN];
	int found = 0;
	while (fscanf(users, "%99s %99s", temp1, temp2) == 2) {
		if (strcmp(temp1, username) == 0) {
			found = 1;
			fprintf(tempfile, "%s %s\n", username, new_password);
		} else {
			fprintf(tempfile, "%s %s\n", temp1, temp2);
		}
	}

	apply_temp_file(users, tempfile, "temp_users.txt");
	unlock_file(users);
	fclose(users);

	if (found) safe_write(*newsock, "Member updated\n", 15);
	else safe_write(*newsock, "Member not found\n", 17);
	return 1;
}

// View all members
int view_members(int *newsock, char *buffer, int ret) {
	(void)buffer;
	(void)ret;
	FILE *members = fopen("members.txt", "r");
	if (!members) {
		perror("Error opening members.txt");
		safe_write(*newsock, "Error: Could not open members.txt", 33);
		return -1;
	}
	lock_file(members, F_RDLCK);

	char temp1[MAX_NAME_LEN];
	char linebuf[128];
	while (fscanf(members, "%99s", temp1) == 1) {
		snprintf(linebuf, sizeof(linebuf), "%s\n", temp1);
		safe_write(*newsock, linebuf, strlen(linebuf));
	}

	unlock_file(members);
	fclose(members);
	safe_write(*newsock, "End of file", 11);
	return 1;
}
