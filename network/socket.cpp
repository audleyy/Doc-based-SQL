#include "socket.h"

bool validPort(const string& port) {
	if (port.empty() || port.length() > 5 || port.find_first_not_of("0123456789") != string::npos) return false;

	int number = stoi(port);

	return number > 0 && number <= 65535;
}

int createServerSocket(const string& host, const string& port) {
	if (!validPort(port)) return -1;

	addrinfo hints{}; // параметры сокета для фильтрации адресов
	hints.ai_family = AF_INET; // ipv4
	hints.ai_socktype = SOCK_STREAM; // потоковый сокет для TCP
	hints.ai_flags = AI_NUMERICSERV | AI_PASSIVE; // порт в числовом формате + привязка адреса

	addrinfo* addresses = nullptr;
	int status = getaddrinfo(host.c_str(), port.c_str(), &hints, &addresses);
	
	if (status != 0) {
		cerr << gai_strerror(status) << endl;
		return -1;
	}

	int serverFD = socket(addresses->ai_family, addresses->ai_socktype, addresses->ai_protocol);

	if (serverFD == -1) {
		freeaddrinfo(addresses);
		return -1;
	}

	int reuse = 1;
	
	if (setsockopt(serverFD, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) == -1 || bind(serverFD, addresses->ai_addr, addresses->ai_addrlen) == -1 || listen(serverFD, 10) == -1) {
		close(serverFD);
		freeaddrinfo(addresses);
		return -1;
	}

	freeaddrinfo(addresses);
	return serverFD;
}

int connectToServer(const string& host, const string& port) {
	if (!validPort(port)) return -1;

	addrinfo hints{};
	hints.ai_family = AF_INET;
	hints.ai_socktype = SOCK_STREAM;
	hints.ai_flags = AI_NUMERICSERV;

	addrinfo* addresses = nullptr;
	int status = getaddrinfo(host.c_str(), port.c_str(), &hints, &addresses);

	if (status != 0) {
    cerr << gai_strerror(status) << endl;
    return -1;
  }

	int clientFd = -1;

  for (addrinfo* address = addresses; address != nullptr; address = address->ai_next) {
    clientFd = socket(address->ai_family, address->ai_socktype, address->ai_protocol);

    if (clientFd == -1) continue;

    if (connect(clientFd, address->ai_addr, address->ai_addrlen) == 0) break;

    close(clientFd);
    clientFd = -1;
  }

  freeaddrinfo(addresses);

  return clientFd;
}

bool sendMessage(int socketFD, const string& message) {
  if (message.find('\n') != string::npos || message.size() > 1024 * 1024) {
		return false;
  }

	string data = message + '\n';
	size_t sent = 0;

	while (sent < data.size()) {
		ssize_t sentBytesCount = send(socketFD, data.c_str() + sent, data.size() - sent, MSG_NOSIGNAL);

		if (sentBytesCount == -1 && errno == EINTR) continue;
    if (sentBytesCount <= 0) return false;

		sent += sentBytesCount;
	}

	return true;
}

bool receiveMessage(int socketFd, string& buffer, string& message) {
  while (true) {
    size_t end = buffer.find('\n');

    if (end != string::npos) {
      if (end > 1024 * 1024) return false;

      message = buffer.substr(0, end);
      buffer.erase(0, end + 1);

      return true;
    }

    if (buffer.size() > 1024 * 1024) return false;

    char chunk[4096];

    ssize_t count = recv(socketFd, chunk, sizeof(chunk), 0);

    if (count == -1 && errno == EINTR) continue;
    if (count <= 0) return false;

    buffer.append(chunk, count);
  }
}

bool setSocketTimeouts(int socketFd, int receiveSeconds, int sendSeconds) {
  timeval receiveTimeout{};
  receiveTimeout.tv_sec = receiveSeconds;

  timeval sendTimeout{};
  sendTimeout.tv_sec = sendSeconds;

  if (setsockopt(socketFd, SOL_SOCKET, SO_RCVTIMEO, &receiveTimeout, sizeof(receiveTimeout)) == -1) {
    return false;
  }

  if (setsockopt(socketFd, SOL_SOCKET, SO_SNDTIMEO, &sendTimeout, sizeof(sendTimeout)) == -1) {
    return false;
  }

  return true;
}
