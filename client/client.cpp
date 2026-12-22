#include "client.h"

int runClient(const string& host, const string& port, const string& database) {
  int clientFd = connectToServer(host, port);

  if (clientFd == -1) {
    cerr << "Connection error" << endl;
    return 1;
  }

  cout << "Connected to server" << endl;

  if (!setSocketTimeouts(clientFd, 30, 10)) {
    close(clientFd);
    return 1;
  }

  string buffer;
  string message;
  string response;

  while (true) {
    cout << "> ";

    if (!getline(cin, message) || message == "exit") break;

    string request;

    if (!createRequest(database, message, request)) {
      cerr << "Invalid request" << endl;
      continue;
    }

    if (!sendMessage(clientFd, request)) {
      cerr << "Send error" << endl;
      close(clientFd);
      return 1;
    }

    if (!receiveMessage(clientFd, buffer, response)) {
      cerr << "Receive error" << endl;
      close(clientFd);
      return 1;
    }

    cout << response << endl;
  }

  close(clientFd);

  return 0;
}