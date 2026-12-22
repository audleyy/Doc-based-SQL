#ifndef SERVER_H
#define SERVER_H

#include "../network/socket.h"
#include "../network/protocol.h"
#include "../src/queryEngine.h"

#include <thread>
#include <mutex>
#include <memory>
#include <chrono>
#include <condition_variable>
#include <unistd.h>

class DatabaseContext {
public:
  SchemeManager schemeManager;
  CollectionStorage storage;
  QueryEngine queries;
  timed_mutex mutex;

  Array<int> requestQueue;
  std::mutex queueMutex;
  condition_variable condition;

  std::mutex clientsMutex;
  int activeClients = 0;

  DatabaseContext() : storage(schemeManager), queries(storage, schemeManager) {}
};

void processClient(int clientFd, shared_ptr<DatabaseContext> database);
int runServer(const string& host, const string& port, bool background = false);

bool registerClient(DatabaseContext& database);
void unregisterClient(DatabaseContext& database);

#endif
