#include "protocol.h"

#include <sstream>
#include <exception>

bool createRequest(const string& database, const string& command, string& request) {
  istringstream stream(command);

  string operation;
  string collection;
  string payload;

  if (!(stream >> operation >> collection)) return false;

  getline(stream, payload);

  if (operation == "INSERT") {
    operation = "insert";
  } else if (operation == "FIND") {
    operation = "find";
  } else if (operation == "DELETE") {
    operation = "delete";
  } else {
    return false;
  }

  try {
    JsonParser parser(payload);
    JsonValue value = parser.parse();

    JsonValue result(JsonType::Object);
    JsonObject& object = result.asObject();

    object.add("database", JsonValue(database));
    object.add("collection", JsonValue(collection));
    object.add("operation", JsonValue(operation));

    if (operation == "insert") {
      if (value.getType() == JsonType::Object) {
        JsonValue documents(JsonType::Array);
        documents.asArray().add(value);

        object.add("data", documents);
      } else if (value.getType() == JsonType::Array) {
        JsonArray& documents = value.asArray();

        if (documents.length() == 0) return false;

        for (size_t i = 0; i < documents.length(); ++i) {
          if (documents.get(i).getType() != JsonType::Object) return false;
        }

        object.add("data", value);
      } else {
        return false;
      }
    } else {
      if (value.getType() != JsonType::Object) return false;

      object.add("query", value);
    }

    JsonSerializer serializer;
    request = serializer.serialize(result);

    return true;
  } catch (const exception&) {
    return false;
  }
}

string createResponse(const string& status, const string& message, const JsonValue& data) {
  JsonValue response(JsonType::Object);
  JsonObject& object = response.asObject();

  int count = data.asArray().length();

  object.add("status", JsonValue(status));
  object.add("message", JsonValue(message));
  object.add("data", data);
  object.add("count", JsonValue(count));

  JsonSerializer serializer;

  return serializer.serialize(response);
}

string processRequest(const string& request, QueryEngine& queries, SchemeManager& schemeManager) {
  try {
    JsonParser parser(request);
    JsonValue value = parser.parse();

    if (value.getType() != JsonType::Object) {
      return createResponse("error", "Expected JSON object");
    }

    JsonObject& object = value.asObject();

    JsonValue* database = object.find("database");
    JsonValue* collection = object.find("collection");
    JsonValue* operation = object.find("operation");

    if (database == nullptr || database->getType() != JsonType::String || database->asString().empty()) {
      return createResponse("error", "Invalid database");
    }

    if (collection == nullptr || collection->getType() != JsonType::String || collection->asString().empty()) {
      return createResponse("error", "Invalid collection");
    }

    if (operation == nullptr || operation->getType() != JsonType::String) {
      return createResponse("error", "Invalid operation");
    }

		if (database->asString() != schemeManager.getName()) {
			return createResponse("error", "Database not found");
		}

		if (schemeManager.getCollection(collection->asString()) == nullptr) {
			return createResponse("error", "Collection not found");
		}

    string operationName = operation->asString();

    if (operationName == "insert") {
      JsonValue* data = object.find("data");

      if (data == nullptr || data->getType() != JsonType::Array) {
        return createResponse("error", "Invalid data");
      }

      JsonArray& documents = data->asArray();

      if (documents.length() == 0) {
        return createResponse("error", "Empty data");
      }

      for (size_t i = 0; i < documents.length(); ++i) {
        if (documents.get(i).getType() != JsonType::Object) {
          return createResponse("error", "Invalid document");
        }
      }

			JsonSerializer serializer;
			string documentsText = serializer.serialize(*data);

			if (!queries.insertMany(collection->asString(), documentsText)) {
				return createResponse("error", "Insert failed");
			}

			return createResponse("success", "Documents inserted");
    } else if (operationName == "find" || operationName == "delete") {
      JsonValue* query = object.find("query");

      if (query == nullptr || query->getType() != JsonType::Object) {
        return createResponse("error", "Invalid query");
      }

      if (operationName == "find") {
        JsonValue result(JsonType::Array);

        if (!queries.findDocuments(collection->asString(), *query, result.asArray())) {
          return createResponse("error", "Find failed");
        }

        return createResponse("success", "Find completed", result);
      } else if (operationName == "delete") {
        JsonSerializer serializer;
        string filterText = serializer.serialize(*query);

        if (!queries.deleteMany(collection->asString(), filterText)) {
          return createResponse("error", "Delete failed");
        }

        return createResponse("success", "Delete completed");
      }
    } else {
      return createResponse("error", "Unknown operation");
    }

    return createResponse("success", "Request validated");
  } catch (const exception&) {
    return createResponse("error", "Invalid request");
  }
}