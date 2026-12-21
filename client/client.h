#ifndef CLIENT_H
#define CLIENT_H

#include "../network/socket.h"
#include "../network/protocol.h"

int runClient(const string& host, const string& port, const string& database);

#endif