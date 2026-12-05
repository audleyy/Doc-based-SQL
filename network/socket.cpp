#include "socket.h"

bool validPort(const string& port) {
	if (port.empty() || port.find_first_not_of("0123456789") != string::npos) return false;

	int number = stoi(port);

	return number > 0 && number <= 65535;
}

int createServerSocket(const string& port) {
	if (!validPort(port)) return -1;

	addrinfo hints{}; // параметры сокета для фильтрации адресов
	hints.ai_family = AF_INET; // ipv4
	hints.ai_socktype = SOCK_STREAM; // потоковый сокет для TCP
	hints.ai_flags = AI_NUMERICSERV; // порт в числовом формате

	addrinfo* addresses = nullptr;
	int status = getaddrinfo("127.0.0.1", port.c_str(), &hints, &addresses);
	
	if (status != 0) {
		cerr << gai_strerror(status) << endl;
		return -1;
	}

	int serverFD = socket(addresses->ai_family, addresses->ai_socktype, addresses->ai_protocol);

	if (serverFD == -1) {
		freeaddrinfo(addresses);
		return -1;
	}

	if (bind(serverFD, addresses->ai_addr, addresses->ai_addrlen) == -1 || listen(serverFD, 10) == -1) {
		freeaddrinfo(addresses);
		return serverFD;
	}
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