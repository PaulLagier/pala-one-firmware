#pragma once
#include <ArduinoJson.h>
#include "src/state.h"
inline void markWebActivity() {}
inline void sendJson(int status,const JsonDocument& doc) {
  std::string out; serializeJson(doc,out);
  server.send(status,"application/json",String(out.c_str()));
}
inline void sendJsonError(int status,const String& error,const char* code=nullptr) {
  JsonDocument doc; doc["ok"]=false; doc["error"]=error.c_str();
  if(code) doc["code"]=code;
  sendJson(status,doc);
}
