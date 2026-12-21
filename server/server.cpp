#include "server.h"

void processClient(int clientFd, shared_ptr<DatabaseContext> database) {
  string buffer;
  string message;

  while (receiveMessage(clientFd, buffer, message)) {
    string response;

    {
      unique_lock<timed_mutex> lock(database->mutex, defer_lock);

      if (!lock.try_lock_for(chrono::seconds(5))) {
        response = createResponse("error", "Database is busy");
      } else {
        response = processRequest(message, database->queries, database->schemeManager);
      }
    }

    if (!sendMessage(clientFd, response)) break;
  }

  close(clientFd);
}

int runServer(const string& host, const string& port) {
  shared_ptr<DatabaseContext> database = make_shared<DatabaseContext>();

  if (!database->schemeManager.load("json/scheme.json")) {
    return 1;
  }

  if (!database->storage.initialize()) return 1;

  int serverFd = createServerSocket(host, port);

  if (serverFd == -1) return 1;

  while (true) {
    int clientFd = accept(serverFd, nullptr, nullptr);

    if (clientFd == -1) {
      if (errno == EINTR) continue;

      close(serverFd);
      return 1;
    }

    thread worker([clientFd, database]() {
      processClient(clientFd, database);
    });

    worker.detach();
  }
}