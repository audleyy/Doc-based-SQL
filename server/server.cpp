#include "server.h"

string executeRequest(int clientFd, const string& message, DatabaseContext& database) {
  unique_lock<mutex> queueLock(database.queueMutex);

  database.requestQueue.pushBack(clientFd);

  chrono::steady_clock::time_point deadline = chrono::steady_clock::now() + chrono::seconds(5);

  while (database.requestQueue.get(0) != clientFd) {
    if (database.condition.wait_until(queueLock, deadline) == cv_status::timeout) {

      if (database.requestQueue.get(0) != clientFd) {
        for (size_t i = 0; i < database.requestQueue.length(); i++) {
          if (database.requestQueue.get(i) == clientFd) {
            database.requestQueue.remove(i);
            break;
          }
        }

        return createResponse("error", "Request timeout");
      }
    }
  }

  queueLock.unlock();

  string response;
  bool failed = false;

  try {
    unique_lock<timed_mutex> lock(database.mutex, defer_lock);

    if (!lock.try_lock_until(deadline)) {
      response = createResponse("error", "Database is busy");
    } else {
      response = processRequest(message, database.queries, database.schemeManager);
    }
  } catch (const exception&) {
    failed = true;
  }

  queueLock.lock();

  database.requestQueue.remove(0);

  queueLock.unlock();

  database.condition.notify_all();

  if (failed) return createResponse("error", "Request failed");

  return response;
}

void processClient(int clientFd, shared_ptr<DatabaseContext> database) {
  string buffer;
  string message;

  try {
    while (receiveMessage(clientFd, buffer, message)) {
      string response = executeRequest(clientFd, message, *database);

      if (!sendMessage(clientFd, response)) break;
    }
  } catch (const exception&) {
    cerr << "Client processing error" << endl;
  }

  close(clientFd);

  unregisterClient(*database);
}

int runServer(const string& host, const string& port, bool background) {
  shared_ptr<DatabaseContext> database = make_shared<DatabaseContext>();

  if (!database->schemeManager.load("json/scheme.json")) {
    return 1;
  }

  if (!database->storage.initialize()) return 1;

  int serverFd = createServerSocket(host, port);

  if (serverFd == -1) return 1;

  if (background && daemon(1, 0) == -1) {
    close(serverFd);
    return 1;
  }

  while (true) {
    int clientFd = accept(serverFd, nullptr, nullptr);

    if (clientFd == -1) {
      if (errno == EINTR) continue;

      close(serverFd);
      return 1;
    }

    if (!setSocketTimeouts(clientFd, 60, 10)) {
      close(clientFd);
      continue;
    }

    if (!registerClient(*database)) {
      sendMessage(clientFd, createResponse("error", "Server is busy"));

      close(clientFd);
      continue;
    }

    thread worker;

    try {
      worker = thread(processClient, clientFd, database);
    } catch (const exception&) {
      close(clientFd);
      unregisterClient(*database);
      continue;
    }

    worker.detach();
  }
}

bool registerClient(DatabaseContext& database) {
  lock_guard<mutex> lock(database.clientsMutex);

  if (database.activeClients >= 10) return false;

  database.activeClients++;

  return true;
}

void unregisterClient(DatabaseContext& database) {
  lock_guard<mutex> lock(database.clientsMutex);

  database.activeClients--;
}