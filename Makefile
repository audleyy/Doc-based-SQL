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

clean:
	rm -f db_server db_client

.PHONY: all clean