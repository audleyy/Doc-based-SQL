#define CATCH_CONFIG_MAIN
#include <catch2/catch.hpp>

#include "../network/socket.h"
#include "../network/protocol.h"

TEST_CASE("Valid port") {
  REQUIRE(validPort("8080"));
  REQUIRE(validPort("1"));
  REQUIRE(validPort("65535"));

  REQUIRE(!validPort("0"));
  REQUIRE(!validPort("65536"));
  REQUIRE(!validPort("abc"));
  REQUIRE(!validPort(""));
}

TEST_CASE("Create request") {
  string request;

  REQUIRE(createRequest("University", "FIND students {}", request));

  JsonParser parser(request);
  JsonValue value = parser.parse();

  JsonObject& object = value.asObject();

  REQUIRE(object.find("database")->asString() == "University");
  REQUIRE(object.find("collection")->asString() == "students");
  REQUIRE(object.find("operation")->asString() == "find");
}

TEST_CASE("Invalid request") {
  string request;

  REQUIRE(!createRequest("University", "UNKNOWN students {}", request));
  REQUIRE(!createRequest("University", "FIND", request));
  REQUIRE(!createRequest("University", "INSERT students {", request));
}

TEST_CASE("Send and receive messages") {
  int sockets[2];

  REQUIRE(socketpair(AF_UNIX, SOCK_STREAM, 0, sockets) == 0);

  string buffer;
  string message;

  REQUIRE(sendMessage(sockets[0], "First message"));
  REQUIRE(sendMessage(sockets[0], "Second message"));

  REQUIRE(receiveMessage(sockets[1], buffer, message));
  REQUIRE(message == "First message");

  REQUIRE(receiveMessage(sockets[1], buffer, message));
  REQUIRE(message == "Second message");

  close(sockets[0]);
  close(sockets[1]);
}

TEST_CASE("Receive timeout") {
  int sockets[2];

  REQUIRE(socketpair(AF_UNIX, SOCK_STREAM, 0, sockets) == 0);
  REQUIRE(setSocketTimeouts(sockets[1], 1, 1));

  string buffer;
  string message;

  REQUIRE(!receiveMessage(sockets[1], buffer, message));

  close(sockets[0]);
  close(sockets[1]);
}

TEST_CASE("Multiple clients", "[server]") {
  int sockets[5];

  for (int i = 0; i < 5; i++) {
    sockets[i] = connectToServer("localhost", "8081");

    REQUIRE(sockets[i] != -1);
  }

  for (int i = 0; i < 5; i++) {
    string request;

    string command =
      "INSERT students {\"name\":\"Student\",\"age\":" +
      to_string(20 + i) + ",\"address\":{\"city\":\"Novosibirsk\"}}";

    REQUIRE(createRequest("University", command, request));
    REQUIRE(sendMessage(sockets[i], request));
  }

  for (int i = 0; i < 5; i++) {
    string buffer;
    string response;

    REQUIRE(receiveMessage(sockets[i], buffer, response));

    JsonParser parser(response);
    JsonValue value = parser.parse();

    REQUIRE(value.asObject().find("status")->asString() == "success");
  }

  string request;
  string buffer;
  string response;

  REQUIRE(createRequest("University", "FIND students {}", request));
  REQUIRE(sendMessage(sockets[0], request));
  REQUIRE(receiveMessage(sockets[0], buffer, response));

  JsonParser parser(response);
  JsonValue value = parser.parse();

  REQUIRE(value.asObject().find("count")->asInt() == 5);

  for (int i = 0; i < 5; i++) {
    close(sockets[i]);
  }
}

JsonValue readResponse(int socketFd) {
  string buffer;
  string response;

  REQUIRE(receiveMessage(socketFd, buffer, response));

  JsonParser parser(response);

  return parser.parse();
}

JsonValue executeCommand(int socketFd, const string& command) {
  string request;

  REQUIRE(createRequest("University", command, request));
  REQUIRE(sendMessage(socketFd, request));

  return readResponse(socketFd);
}

TEST_CASE("Insert, find and delete", "[server]") {
  int fd = connectToServer("localhost", "8081");

  REQUIRE(fd != -1);

  JsonValue response = executeCommand(fd, "INSERT teachers {\"name\":\"TestTeacher\",\"subject\":\"Math\"}");

  REQUIRE(response.asObject().find("status")->asString() == "success");

  response = executeCommand(fd,
    "FIND teachers {\"name\":\"TestTeacher\"}");

  REQUIRE(response.asObject().find("count")->asInt() == 1);

  response = executeCommand(fd,
    "DELETE teachers {\"name\":\"TestTeacher\"}");

  REQUIRE(response.asObject().find("status")->asString() == "success");

  response = executeCommand(fd,
    "FIND teachers {\"name\":\"TestTeacher\"}");

  REQUIRE(response.asObject().find("count")->asInt() == 0);

  close(fd);
}

TEST_CASE("Invalid server request", "[server]") {
  int fd = connectToServer("localhost", "8081");

  REQUIRE(fd != -1);
  REQUIRE(sendMessage(fd, "Invalid JSON"));

  JsonValue response = readResponse(fd);

  REQUIRE(response.asObject().find("status")->asString() == "error");

  response = executeCommand(fd, "FIND students {}");

  REQUIRE(response.asObject().find("status")->asString() == "success");

  close(fd);
}

TEST_CASE("Reconnect client", "[server]") {
  int fd = connectToServer("localhost", "8081");

  REQUIRE(fd != -1);

  close(fd);

  fd = connectToServer("localhost", "8081");

  REQUIRE(fd != -1);

  JsonValue response = executeCommand(fd, "FIND students {}");

  REQUIRE(response.asObject().find("status")->asString() == "success");

  close(fd);
}

TEST_CASE("Concurrent insert", "[server]") {
  int sockets[5];

  for (int i = 0; i < 5; i++) {
    sockets[i] = connectToServer("localhost", "8081");

    REQUIRE(sockets[i] != -1);
  }

  for (int i = 0; i < 10; i++) {
    for (int j = 0; j < 5; j++) {
      string request;

      REQUIRE(createRequest("University",
        "INSERT students {\"name\":\"LoadTest\",\"age\":20,"
        "\"address\":{\"city\":\"Novosibirsk\"}}",
        request));

      REQUIRE(sendMessage(sockets[j], request));
    }

    for (int j = 0; j < 5; j++) {
      JsonValue response = readResponse(sockets[j]);

      REQUIRE(response.asObject().find("status")->asString() == "success");
    }
  }

  JsonValue response = executeCommand(sockets[0],
    "FIND students {\"name\":\"LoadTest\"}");

  REQUIRE(response.asObject().find("count")->asInt() == 50);

  response = executeCommand(sockets[0],
    "DELETE students {\"name\":\"LoadTest\"}");

  REQUIRE(response.asObject().find("status")->asString() == "success");

  for (int i = 0; i < 5; i++) {
    close(sockets[i]);
  }
}