// Arduino-ESP32 WebServer on a host TCP socket (core/webserver.cpp), so the
// firmware's own src/web routes can be used from a browser on localhost.
//
// Same model as the real one: begin() listens, the firmware calls
// handleClient() from its loop, one request is handled per call, and the
// connection is closed after the response. Multipart file parts reach the
// route's upload handler in HTTP_UPLOAD_BUFLEN chunks, like on the device.
#ifndef SIM_WEBSERVER_H
#define SIM_WEBSERVER_H
#include <functional>
#include <map>
#include <vector>
#include "Arduino.h"
#include "WiFiClient.h"

typedef enum { HTTP_ANY, HTTP_GET, HTTP_HEAD, HTTP_POST, HTTP_PUT, HTTP_PATCH, HTTP_DELETE, HTTP_OPTIONS } HTTPMethod;
enum HTTPUploadStatus { UPLOAD_FILE_START, UPLOAD_FILE_WRITE, UPLOAD_FILE_END, UPLOAD_FILE_ABORTED };
#define CONTENT_LENGTH_UNKNOWN ((size_t)-1)
#define HTTP_UPLOAD_BUFLEN 1436

struct HTTPUpload {
  HTTPUploadStatus status = UPLOAD_FILE_START;
  String filename, name, type;
  size_t totalSize = 0, currentSize = 0;
  uint8_t buf[HTTP_UPLOAD_BUFLEN];
};

class WebServer {
public:
  using THandlerFunction = std::function<void()>;
  explicit WebServer(int port = 80) : port_(port) {}
  ~WebServer();
  void begin();
  void stop();
  void close() { stop(); }
  void handleClient();
  void on(const String& uri, THandlerFunction fn) { on(uri, HTTP_ANY, fn); }
  void on(const String& uri, HTTPMethod m, THandlerFunction fn) { on(uri, m, fn, nullptr); }
  void on(const String& uri, HTTPMethod m, THandlerFunction fn, THandlerFunction upload) {
    routes_.push_back({uri, m, fn, upload});
  }
  void onNotFound(THandlerFunction fn) { notFound_ = fn; }

  void send(int code, const char* type = nullptr, const String& content = String());
  void send(int code, const String& type, const String& content) { send(code, type.c_str(), content); }
  void send(int code, const char* type, const char* content) { send(code, type, String(content)); }
  void send_P(int code, const char* type, const char* content) { send(code, type, String(content)); }
  void send_P(int code, const char* type, const char* content, size_t n) { send(code, type, String(content, n)); }
  void sendHeader(const String& name, const String& value, bool first = false);
  void sendContent(const String& s) { sendContent(s.c_str(), s.length()); }
  void sendContent(const char* p, size_t n);
  void setContentLength(size_t n) { contentLength_ = n; }

  bool hasArg(const String& name) const;
  String arg(const String& name) const;
  String arg(int i) const;
  String argName(int i) const;
  int args() const { return (int)args_.size(); }
  String uri() const { return uri_; }
  HTTPMethod method() const { return method_; }
  String header(const String& name) const;
  bool hasHeader(const String& name) const;
  void collectHeaders(const char**, size_t) {}  // all request headers are kept
  HTTPUpload& upload() { return upload_; }
  WiFiClient client() { return WiFiClient(fd_); }

private:
  struct Route {
    String uri;
    HTTPMethod method;
    THandlerFunction fn, upload;
  };
  struct Pending {
    int fd;
    std::string data;
    uint64_t since;
  };
  void serve(Pending& p, size_t headerEnd);
  void parseQuery(const std::string& q);
  bool readBody(Pending& p, size_t n, std::string& out);
  void handleMultipart(const Route* r, const std::string& body, const std::string& boundary,
                       bool truncated);
  void rawSend(const void* p, size_t n);

  int port_;
  int listenFd_ = -1;
  int fd_ = -1;  // connection being served
  std::vector<Pending> pending_;
  std::vector<Route> routes_;
  THandlerFunction notFound_;
  HTTPUpload upload_;
  // Current request / response.
  String uri_;
  HTTPMethod method_ = HTTP_GET;
  std::vector<std::pair<String, String>> args_;
  std::vector<std::pair<String, String>> reqHeaders_;
  std::string respHeaders_;
  size_t contentLength_ = CONTENT_LENGTH_UNKNOWN;
  bool responded_ = false;
  bool chunked_ = false;
};
#endif
