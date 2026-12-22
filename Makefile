CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -pthread

SOURCES = main.cpp \
          client/client.cpp \
          server/server.cpp \
          $(wildcard network/*.cpp json/*.cpp src/*.cpp)

HEADERS = $(wildcard client/*.h server/*.h network/*.h json/*.h src/*.h includes/*.h)

all: db_server db_client

db_server: $(SOURCES) $(HEADERS)
	$(CXX) $(CXXFLAGS) $(SOURCES) -o db_server

db_client: db_server
	cp db_server db_client

network_tests: tests/networkTests.cpp $(SOURCES) $(HEADERS)
	$(CXX) $(CXXFLAGS) tests/networkTests.cpp \
	$(wildcard network/*.cpp json/*.cpp src/*.cpp) \
	-o network_tests

test: network_tests
	./network_tests "~[server]"

test-server: network_tests
	./network_tests "[server]"

clean:
	rm -f db_server db_client network_tests

.PHONY: all clean
