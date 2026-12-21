#ifndef NETWORK_SOCKET_H
#define NETWORK_SOCKET_H

#include <string>
#include <sys/socket.h>
#include <netdb.h>
#include <unistd.h>
#include <cerrno>
#include <iostream>

using namespace std;

bool validPort(const string& port);

int createServerSocket(const string& host, const string& port);
int connectToServer(const string& host, const string& port);

bool sendMessage(int socketFD, const string& message);
bool receiveMessage(int socketFd, string& buffer, string& message);

#endif