#ifndef USER_H
#define USER_H
#include "../UTILS/common.h"

int register_user(int *newsock, char *buffer, int ret);
int login_user(int *newsock, char *buffer, int ret);
int forgot_password(int *newsock, char *buffer, int ret);
int add_member(int *newsock, char *buffer, int ret);
int delete_member(int *newsock, char *buffer, int ret);
int update_member(int *newsock, char *buffer, int ret);
int view_members(int *newsock, char *buffer, int ret);

#endif // USER_H
