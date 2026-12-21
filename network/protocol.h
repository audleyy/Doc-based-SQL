#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <string>

#include "../json/jsonParser.h"
#include "../json/jsonSerializer.h"
#include "../src/queryEngine.h"

using namespace std;

bool createRequest(const string& database, const string& command, string& request);
string createResponse(const string& status, const string& message, const JsonValue& data = JsonValue(JsonType::Array));
string processRequest(const string& request, QueryEngine& queries,SchemeManager& schemeManager);

#endif