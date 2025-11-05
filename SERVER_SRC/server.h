#ifndef SERVER_H
#define SERVER_H
#include "../UTILS/common.h"

void start_server(int port);
void *client_handler(void *arg);

#endif // SERVER_H
