#include "server/server.h"
#include "client/client.h"
#include "network/socket.h"

#include <filesystem>
#include <iostream>
#include <string>

using namespace std;

int main(int argc, char* argv[]) {
  string program = filesystem::path(argv[0]).filename().string();

  if (program != "db_server" && program != "db_client") {
    cerr << "Unknown program" << endl;
    return 1;
  }

  string host = "127.0.0.1";
  string port = "8080";
  string database;

  for (int i = 1; i < argc; i += 2) {
    if (i + 1 >= argc) {
      cerr << "Missing argument value" << endl;
      return 1;
    }

    string argument = argv[i];
    string value = argv[i + 1];

    if (value.empty() || value.find("--") == 0) {
      cerr << "Invalid argument value" << endl;
      return 1;
    }

    if (argument == "--host") {
      host = value;
    } else if (argument == "--port") {
      port = value;
    } else if (argument == "--database" && program == "db_client") {
      database = value;
    } else {
      cerr << "Unknown argument: " << argument << endl;
      return 1;
    }
  }

  if (!validPort(port)) {
    cerr << "Invalid port" << endl;
    return 1;
  }

  if (program == "db_server") {
    return runServer(host, port);
  }

  if (database.empty()) {
    cerr << "Database is not specified" << endl;
    return 1;
  }

  return runClient(host, port, database);
}