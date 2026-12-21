#ifndef SERVER_H
#define SERVER_H

#include "../network/socket.h"
#include "../network/protocol.h"
#include "../src/queryEngine.h"

#include <thread>
#include <mutex>
#include <memory>
#include <chrono>

class DatabaseContext {
public:
  SchemeManager schemeManager;
  CollectionStorage storage;
  QueryEngine queries;
  timed_mutex mutex;

  DatabaseContext() : storage(schemeManager), queries(storage, schemeManager) {}
};

void processClient(int clientFd, QueryEngine& queries, SchemeManager& schemeManager);
int runServer(const string& host, const string& port);

#endif