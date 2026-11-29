// WebServer over a host TCP socket. See shim/WebServer.h.
//
// Everything happens inside handleClient(), on the firmware's thread, as on
// the device: the upload screen calls it from its idle tick, and while a
// request is being handled the device does nothing else.
#include <WebServer.h>

#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>

#include <algorithm>
#include <cerrno>
#include <cstdarg>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <string>

namespace {

constexpr size_t kNotSet = (size_t)-2;   // setContentLength() not called
constexpr int kBodyTimeoutMs = 5000;
constexpr uint64_t kIdleDropMs = 10000;  // browser preconnects that never send

#if defined(MSG_NOSIGNAL)
constexpr int kSendFlags = MSG_NOSIGNAL;
#else
constexpr int kSendFlags = 0;            // macOS: SO_NOSIGPIPE on the socket
#endif

uint64_t wallMs() {
  return (uint64_t)std::chrono::duration_cast<std::chrono::milliseconds>(
             std::chrono::steady_clock::now().time_since_epoch()).count();
}

void logf(const char* fmt, ...) __attribute__((format(printf, 1, 2)));
void logf(const char* fmt, ...) {
  char buf[512];
  va_list ap;
  va_start(ap, fmt);
  int n = std::vsnprintf(buf, sizeof buf, fmt, ap);
  va_end(ap);
  // Not firmware output, so not hidden by --quiet.
  if (n > 0) std::fwrite(buf, 1, std::min((size_t)n, sizeof buf - 1), stderr);
}

bool sendAll(int fd, const void* p, size_t n) {
  const char* c = (const char*)p;
  while (n) {
    ssize_t k = ::send(fd, c, n, kSendFlags);
    if (k < 0 && errno == EINTR) continue;
    if (k < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
      pollfd pfd{fd, POLLOUT, 0};
      if (::poll(&pfd, 1, kBodyTimeoutMs) <= 0) return false;
      continue;
    }
    if (k <= 0) return false;
    c += k;
    n -= (size_t)k;
  }
  return true;
}

std::string urlDecode(const std::string& s) {
  std::string out;
  out.reserve(s.size());
  for (size_t i = 0; i < s.size(); i++) {
    char c = s[i];
    if (c == '+') out += ' ';
    else if (c == '%' && i + 2 < s.size() && isxdigit((unsigned char)s[i + 1]) && isxdigit((unsigned char)s[i + 2])) {
      out += (char)std::strtol(s.substr(i + 1, 2).c_str(), nullptr, 16);
      i += 2;
    } else out += c;
  }
  return out;
}

std::string lower(std::string s) {
  for (char& c : s) c = (char)tolower((unsigned char)c);
  return s;
}

// Value of `key="..."` (or key=token) in a header like Content-Disposition.
std::string headerParam(const std::string& h, const std::string& key) {
  std::string lh = lower(h);
  size_t p = 0;
  while ((p = lh.find(key + "=", p)) != std::string::npos) {
    if (p == 0 || lh[p - 1] == ' ' || lh[p - 1] == ';') {
      p += key.size() + 1;
      if (p < h.size() && h[p] == '"') {
        size_t e = h.find('"', p + 1);
        return h.substr(p + 1, e == std::string::npos ? std::string::npos : e - p - 1);
      }
      size_t e = h.find_first_of("; ", p);
      return h.substr(p, e == std::string::npos ? std::string::npos : e - p);
    }
    p++;
  }
  return "";
}

const char* reason(int code) {
  switch (code) {
    case 200: return "OK";
    case 204: return "No Content";
    case 301: return "Moved Permanently";
    case 302: return "Found";
    case 303: return "See Other";
    case 400: return "Bad Request";
    case 404: return "Not Found";
    case 405: return "Method Not Allowed";
    case 409: return "Conflict";
    case 413: return "Payload Too Large";
    case 500: return "Internal Server Error";
    default: return "";
  }
}

const char* methodName(HTTPMethod m) {
  switch (m) {
    case HTTP_GET: return "GET";
    case HTTP_HEAD: return "HEAD";
    case HTTP_POST: return "POST";
    case HTTP_PUT: return "PUT";
    case HTTP_PATCH: return "PATCH";
    case HTTP_DELETE: return "DELETE";
    case HTTP_OPTIONS: return "OPTIONS";
    default: return "?";
  }
}

}  // namespace

size_t WiFiClient::write(const uint8_t* p, size_t n) {
  if (fd_ < 0) return 0;
  return sendAll(fd_, p, n) ? n : 0;
}

WebServer::~WebServer() { stop(); }

void WebServer::begin() {
  if (listenFd_ >= 0) return;
  int port = sim::httpPort();
  int fd = ::socket(AF_INET, SOCK_STREAM, 0);
  int one = 1;
  ::setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
  sockaddr_in a{};
  a.sin_family = AF_INET;
  a.sin_port = htons((uint16_t)port);
  a.sin_addr.s_addr = sim::httpPublic() ? htonl(INADDR_ANY) : htonl(INADDR_LOOPBACK);
  if (::bind(fd, (sockaddr*)&a, sizeof a) < 0 || ::listen(fd, 8) < 0) {
    logf("[sim] web: cannot listen on port %d: %s (try --http-port)\n", port, std::strerror(errno));
    ::close(fd);
    return;
  }
  ::fcntl(fd, F_SETFL, ::fcntl(fd, F_GETFL) | O_NONBLOCK);
  listenFd_ = fd;
  logf("[sim] web: serving the device's pages at http://localhost:%d/\n", port);
}

void WebServer::stop() {
  for (auto& p : pending_) ::close(p.fd);
  pending_.clear();
  if (listenFd_ >= 0) {
    ::close(listenFd_);
    listenFd_ = -1;
    logf("[sim] web: stopped\n");
  }
}

void WebServer::handleClient() {
  if (listenFd_ < 0) return;
  for (;;) {
    int c = ::accept(listenFd_, nullptr, nullptr);
    if (c < 0) break;
    ::fcntl(c, F_SETFL, ::fcntl(c, F_GETFL) | O_NONBLOCK);
#if defined(SO_NOSIGPIPE)
    int one = 1;
    ::setsockopt(c, SOL_SOCKET, SO_NOSIGPIPE, &one, sizeof one);
#endif
    pending_.push_back({c, std::string(), wallMs()});
  }
  // Like the device, handle at most one request per call.
  for (size_t i = 0; i < pending_.size(); i++) {
    Pending& p = pending_[i];
    char buf[4096];
    bool closed = false;
    for (;;) {
      ssize_t k = ::recv(p.fd, buf, sizeof buf, 0);
      if (k > 0) { p.data.append(buf, (size_t)k); p.since = wallMs(); continue; }
      if (k == 0 || (errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR)) closed = true;
      break;
    }
    size_t end = p.data.find("\r\n\r\n");
    if (end != std::string::npos) {
      Pending mine = std::move(p);
      pending_.erase(pending_.begin() + (long)i);
      serve(mine, end);
      ::close(mine.fd);
      return;
    }
    if (closed || wallMs() - p.since > kIdleDropMs) {
      ::close(p.fd);
      pending_.erase(pending_.begin() + (long)i);
      i--;
    }
  }
}

bool WebServer::readBody(Pending& p, size_t n, std::string& out) {
  while (out.size() < n) {
    pollfd pfd{p.fd, POLLIN, 0};
    if (::poll(&pfd, 1, kBodyTimeoutMs) <= 0) return false;
    char buf[65536];
    ssize_t k = ::recv(p.fd, buf, std::min(sizeof buf, n - out.size()), 0);
    if (k < 0 && (errno == EAGAIN || errno == EINTR)) continue;
    if (k <= 0) return false;
    out.append(buf, (size_t)k);
  }
  return true;
}

void WebServer::parseQuery(const std::string& q) {
  size_t i = 0;
  while (i <= q.size()) {
    size_t amp = q.find('&', i);
    if (amp == std::string::npos) amp = q.size();
    std::string kv = q.substr(i, amp - i);
    if (!kv.empty()) {
      size_t eq = kv.find('=');
      std::string k = urlDecode(kv.substr(0, eq));
      std::string v = eq == std::string::npos ? "" : urlDecode(kv.substr(eq + 1));
      args_.push_back({String(k.c_str()), String(v.data(), (unsigned)v.size())});
    }
    i = amp + 1;
  }
}

void WebServer::serve(Pending& p, size_t headerEnd) {
  fd_ = p.fd;
  args_.clear();
  reqHeaders_.clear();
  respHeaders_.clear();
  contentLength_ = kNotSet;
  responded_ = false;
  chunked_ = false;

  std::string head = p.data.substr(0, headerEnd);
  std::string body = p.data.substr(headerEnd + 4);

  // Request line.
  size_t eol = head.find("\r\n");
  std::string line = head.substr(0, eol);
  size_t s1 = line.find(' '), s2 = line.find(' ', s1 + 1);
  std::string m = line.substr(0, s1), target = line.substr(s1 + 1, s2 - s1 - 1);
  method_ = m == "GET" ? HTTP_GET : m == "POST" ? HTTP_POST : m == "HEAD" ? HTTP_HEAD
          : m == "PUT" ? HTTP_PUT : m == "DELETE" ? HTTP_DELETE : m == "PATCH" ? HTTP_PATCH
          : m == "OPTIONS" ? HTTP_OPTIONS : HTTP_ANY;
  size_t qm = target.find('?');
  uri_ = urlDecode(target.substr(0, qm)).c_str();
  if (qm != std::string::npos) parseQuery(target.substr(qm + 1));

  // Headers.
  size_t pos = eol == std::string::npos ? head.size() : eol + 2;
  while (pos < head.size()) {
    size_t e = head.find("\r\n", pos);
    if (e == std::string::npos) e = head.size();
    std::string h = head.substr(pos, e - pos);
    size_t c = h.find(':');
    if (c != std::string::npos) {
      size_t v = h.find_first_not_of(' ', c + 1);
      reqHeaders_.push_back({String(h.substr(0, c).c_str()), String(v == std::string::npos ? "" : h.substr(v).c_str())});
    }
    pos = e + 2;
  }

  const Route* route = nullptr;
  for (const Route& r : routes_)
    if (r.uri == uri_ && (r.method == HTTP_ANY || r.method == method_)) { route = &r; break; }
  std::string ctype = std::string(header("Content-Type").c_str());
  const bool multipart = method_ == HTTP_POST && lower(ctype).rfind("multipart/form-data", 0) == 0;

  size_t len = (size_t)std::strtoull(header("Content-Length").c_str(), nullptr, 10);
  if (body.size() < len && !readBody(p, len, body)) {
    logf("[sim] web: %s %s: client went away mid-body\n", m.c_str(), uri_.c_str());
    // The ESP32 core has streamed the file part so far; it then reports
    // UPLOAD_FILE_ABORTED and never runs the route handler.
    if (multipart) handleMultipart(route, body, headerParam(ctype, "boundary"), true);
    fd_ = -1;
    return;
  }
  body.resize(std::min(body.size(), len));

  if (multipart) {
    handleMultipart(route, body, headerParam(ctype, "boundary"), false);
  } else if (!body.empty()) {
    if (lower(ctype).rfind("application/x-www-form-urlencoded", 0) == 0) parseQuery(body);
    args_.push_back({"plain", String(body.data(), (unsigned)body.size())});
  }

  if (route) route->fn();
  else if (notFound_) notFound_();
  else send(404, "text/plain", String("Not found: ") + uri_);
  if (chunked_) rawSend("0\r\n\r\n", 5);

  logf("[sim] web: %s %s%s\n", methodName(method_), uri_.c_str(), responded_ ? "" : " (no response)");
  fd_ = -1;
}

void WebServer::handleMultipart(const Route* r, const std::string& body, const std::string& boundary,
                                bool truncated) {
  if (boundary.empty()) return;
  const std::string delim = "--" + boundary;
  size_t pos = body.find(delim);
  while (pos != std::string::npos) {
    pos += delim.size();
    if (body.compare(pos, 2, "--") == 0) break;       // closing delimiter
    pos += 2;                                          // CRLF after the delimiter
    size_t hEnd = body.find("\r\n\r\n", pos);
    if (hEnd == std::string::npos) break;
    std::string disp, type;
    for (size_t h = pos; h < hEnd;) {
      size_t e = body.find("\r\n", h);
      if (e == std::string::npos || e > hEnd) e = hEnd;
      std::string line = body.substr(h, e - h);
      std::string ll = lower(line);
      if (ll.rfind("content-disposition:", 0) == 0) disp = line;
      else if (ll.rfind("content-type:", 0) == 0) type = line.substr(line.find(':') + 1), type.erase(0, type.find_first_not_of(' '));
      h = e + 2;
    }
    size_t dStart = hEnd + 4;
    size_t next = body.find("\r\n" + delim, dStart);
    const bool cut = next == std::string::npos;
    if (cut && !truncated) break;
    if (cut) next = body.size();
    std::string name = headerParam(disp, "name");
    bool isFile = lower(disp).find("filename=") != std::string::npos;
    if (cut && !isFile) break;
    if (!isFile) {
      args_.push_back({String(name.c_str()), String(body.data() + dStart, (unsigned)(next - dStart))});
    } else if (r && r->upload) {
      // Same sequence as the ESP32 core: START, WRITE per full buffer (and
      // the rest), then END, or ABORTED when the body was cut short.
      // totalSize counts bytes handed over so far.
      upload_.filename = headerParam(disp, "filename").c_str();
      upload_.name = name.c_str();
      upload_.type = type.c_str();
      upload_.totalSize = 0;
      upload_.currentSize = 0;
      upload_.status = UPLOAD_FILE_START;
      r->upload();
      for (size_t o = dStart; o < next; o += HTTP_UPLOAD_BUFLEN) {
        size_t n = std::min((size_t)HTTP_UPLOAD_BUFLEN, next - o);
        std::memcpy(upload_.buf, body.data() + o, n);
        upload_.currentSize = n;
        upload_.status = UPLOAD_FILE_WRITE;
        r->upload();
        upload_.totalSize += n;
      }
      upload_.currentSize = 0;
      upload_.status = cut ? UPLOAD_FILE_ABORTED : UPLOAD_FILE_END;
      r->upload();
      if (cut) {
        logf("[sim] web: upload of %s aborted after %zu bytes\n", upload_.filename.c_str(), upload_.totalSize);
        return;
      }
      logf("[sim] web: received %s (%zu bytes)\n", upload_.filename.c_str(), upload_.totalSize);
    }
    pos = next + 2;
  }
}

void WebServer::rawSend(const void* p, size_t n) {
  if (fd_ >= 0 && !sendAll(fd_, p, n)) fd_ = -1;
}

void WebServer::sendHeader(const String& name, const String& value, bool first) {
  std::string h = std::string(name.c_str()) + ": " + value.c_str() + "\r\n";
  if (first) respHeaders_.insert(0, h);
  else respHeaders_ += h;
}

void WebServer::send(int code, const char* type, const String& content) {
  if (responded_) {  // a second send() would be a firmware bug; mirror it to the log
    logf("[sim] web: warning: %s sent a second response\n", uri_.c_str());
    return;
  }
  responded_ = true;
  std::string h = "HTTP/1.1 " + std::to_string(code) + " " + reason(code) + "\r\n";
  if (type && *type) h += std::string("Content-Type: ") + type + "\r\n";
  if (contentLength_ == CONTENT_LENGTH_UNKNOWN) {
    chunked_ = true;
    h += "Transfer-Encoding: chunked\r\n";
  } else {
    size_t n = contentLength_ == kNotSet ? content.length() : contentLength_;
    h += "Content-Length: " + std::to_string(n) + "\r\n";
  }
  h += respHeaders_;
  h += "Connection: close\r\n\r\n";
  rawSend(h.data(), h.size());
  if (content.length()) sendContent(content.c_str(), content.length());
}

void WebServer::sendContent(const char* p, size_t n) {
  if (!chunked_) { rawSend(p, n); return; }
  char len[24];
  int k = std::snprintf(len, sizeof len, "%zx\r\n", n);
  rawSend(len, (size_t)k);
  rawSend(p, n);
  rawSend("\r\n", 2);
}

bool WebServer::hasArg(const String& name) const {
  for (auto& a : args_) if (a.first == name) return true;
  return false;
}
String WebServer::arg(const String& name) const {
  for (auto& a : args_) if (a.first == name) return a.second;
  return String();
}
String WebServer::arg(int i) const { return i >= 0 && i < (int)args_.size() ? args_[i].second : String(); }
String WebServer::argName(int i) const { return i >= 0 && i < (int)args_.size() ? args_[i].first : String(); }
String WebServer::header(const String& name) const {
  std::string n = lower(name.c_str());
  for (auto& h : reqHeaders_) if (lower(h.first.c_str()) == n) return h.second;
  return String();
}
bool WebServer::hasHeader(const String& name) const {
  std::string n = lower(name.c_str());
  for (auto& h : reqHeaders_) if (lower(h.first.c_str()) == n) return true;
  return false;
}
