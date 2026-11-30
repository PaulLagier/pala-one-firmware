#include "src/hal/ota.h"

#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <WiFiClient.h>
#include <WiFiClientSecure.h>
#include <esp_ota_ops.h>

#include "src/config.h"

// ISRG Root X1 and X2 only, instead of the IDF's full Mozilla bundle (~69 KB
// of flash). GitHub Pages serves Let's Encrypt certificates; if it moves to
// another CA, that CA's root has to be added here or OTA checks will fail.
static constexpr const char kOtaRootCAs[] =
    "-----BEGIN CERTIFICATE-----\n"
    "MIIFazCCA1OgAwIBAgIRAIIQz7DSQONZRGPgu2OCiwAwDQYJKoZIhvcNAQELBQAw\n"
    "TzELMAkGA1UEBhMCVVMxKTAnBgNVBAoTIEludGVybmV0IFNlY3VyaXR5IFJlc2Vh\n"
    "cmNoIEdyb3VwMRUwEwYDVQQDEwxJU1JHIFJvb3QgWDEwHhcNMTUwNjA0MTEwNDM4\n"
    "WhcNMzUwNjA0MTEwNDM4WjBPMQswCQYDVQQGEwJVUzEpMCcGA1UEChMgSW50ZXJu\n"
    "ZXQgU2VjdXJpdHkgUmVzZWFyY2ggR3JvdXAxFTATBgNVBAMTDElTUkcgUm9vdCBY\n"
    "MTCCAiIwDQYJKoZIhvcNAQEBBQADggIPADCCAgoCggIBAK3oJHP0FDfzm54rVygc\n"
    "h77ct984kIxuPOZXoHj3dcKi/vVqbvYATyjb3miGbESTtrFj/RQSa78f0uoxmyF+\n"
    "0TM8ukj13Xnfs7j/EvEhmkvBioZxaUpmZmyPfjxwv60pIgbz5MDmgK7iS4+3mX6U\n"
    "A5/TR5d8mUgjU+g4rk8Kb4Mu0UlXjIB0ttov0DiNewNwIRt18jA8+o+u3dpjq+sW\n"
    "T8KOEUt+zwvo/7V3LvSye0rgTBIlDHCNAymg4VMk7BPZ7hm/ELNKjD+Jo2FR3qyH\n"
    "B5T0Y3HsLuJvW5iB4YlcNHlsdu87kGJ55tukmi8mxdAQ4Q7e2RCOFvu396j3x+UC\n"
    "B5iPNgiV5+I3lg02dZ77DnKxHZu8A/lJBdiB3QW0KtZB6awBdpUKD9jf1b0SHzUv\n"
    "KBds0pjBqAlkd25HN7rOrFleaJ1/ctaJxQZBKT5ZPt0m9STJEadao0xAH0ahmbWn\n"
    "OlFuhjuefXKnEgV4We0+UXgVCwOPjdAvBbI+e0ocS3MFEvzG6uBQE3xDk3SzynTn\n"
    "jh8BCNAw1FtxNrQHusEwMFxIt4I7mKZ9YIqioymCzLq9gwQbooMDQaHWBfEbwrbw\n"
    "qHyGO0aoSCqI3Haadr8faqU9GY/rOPNk3sgrDQoo//fb4hVC1CLQJ13hef4Y53CI\n"
    "rU7m2Ys6xt0nUW7/vGT1M0NPAgMBAAGjQjBAMA4GA1UdDwEB/wQEAwIBBjAPBgNV\n"
    "HRMBAf8EBTADAQH/MB0GA1UdDgQWBBR5tFnme7bl5AFzgAiIyBpY9umbbjANBgkq\n"
    "hkiG9w0BAQsFAAOCAgEAVR9YqbyyqFDQDLHYGmkgJykIrGF1XIpu+ILlaS/V9lZL\n"
    "ubhzEFnTIZd+50xx+7LSYK05qAvqFyFWhfFQDlnrzuBZ6brJFe+GnY+EgPbk6ZGQ\n"
    "3BebYhtF8GaV0nxvwuo77x/Py9auJ/GpsMiu/X1+mvoiBOv/2X/qkSsisRcOj/KK\n"
    "NFtY2PwByVS5uCbMiogziUwthDyC3+6WVwW6LLv3xLfHTjuCvjHIInNzktHCgKQ5\n"
    "ORAzI4JMPJ+GslWYHb4phowim57iaztXOoJwTdwJx4nLCgdNbOhdjsnvzqvHu7Ur\n"
    "TkXWStAmzOVyyghqpZXjFaH3pO3JLF+l+/+sKAIuvtd7u+Nxe5AW0wdeRlN8NwdC\n"
    "jNPElpzVmbUq4JUagEiuTDkHzsxHpFKVK7q4+63SM1N95R1NbdWhscdCb+ZAJzVc\n"
    "oyi3B43njTOQ5yOf+1CceWxG1bQVs5ZufpsMljq4Ui0/1lvh+wjChP4kqKOJ2qxq\n"
    "4RgqsahDYVvTH9w7jXbyLeiNdd8XM2w9U/t7y0Ff/9yi0GE44Za4rF2LN9d11TPA\n"
    "mRGunUHBcnWEvgJBQl9nJEiU0Zsnvgc/ubhPgXRR4Xq37Z0j4r7g1SgEEzwxA57d\n"
    "emyPxgcYxn/eR44/KJ4EBs+lVDR3veyJm+kXQ99b21/+jh5Xos1AnX5iItreGCc=\n"
    "-----END CERTIFICATE-----\n"
    "-----BEGIN CERTIFICATE-----\n"
    "MIICGzCCAaGgAwIBAgIQQdKd0XLq7qeAwSxs6S+HUjAKBggqhkjOPQQDAzBPMQsw\n"
    "CQYDVQQGEwJVUzEpMCcGA1UEChMgSW50ZXJuZXQgU2VjdXJpdHkgUmVzZWFyY2gg\n"
    "R3JvdXAxFTATBgNVBAMTDElTUkcgUm9vdCBYMjAeFw0yMDA5MDQwMDAwMDBaFw00\n"
    "MDA5MTcxNjAwMDBaME8xCzAJBgNVBAYTAlVTMSkwJwYDVQQKEyBJbnRlcm5ldCBT\n"
    "ZWN1cml0eSBSZXNlYXJjaCBHcm91cDEVMBMGA1UEAxMMSVNSRyBSb290IFgyMHYw\n"
    "EAYHKoZIzj0CAQYFK4EEACIDYgAEzZvVn4CDCuwJSvMWSj5cz3es3mcFDR0HttwW\n"
    "+1qLFNvicWDEukWVEYmO6gbf9yoWHKS5xcUy4APgHoIYOIvXRdgKam7mAHf7AlF9\n"
    "ItgKbppbd9/w+kHsOdx1ymgHDB/qo0IwQDAOBgNVHQ8BAf8EBAMCAQYwDwYDVR0T\n"
    "AQH/BAUwAwEB/zAdBgNVHQ4EFgQUfEKWrt5LSDv6kviejM9ti6lyN5UwCgYIKoZI\n"
    "zj0EAwMDaAAwZQIwe3lORlCEwkSHRhtFcP9Ymd70/aTSVaYgLXTWNLxBo1BfASdW\n"
    "tL4ndQavEi51mI38AjEAi/V3bNTIZargCyzuFJ0nN6T5U6VR5CmD1/iQMVtCnwr1\n"
    "/q4AaOeMSQ+2b1tbFfLn\n"
    "-----END CERTIFICATE-----\n"
;

static constexpr const char* kOtaBaseUrl =
    "https://paullagier.github.io/pala-one-firmware/";

// How long to wait for the next data chunk before aborting the download.
static constexpr uint32_t kDownloadStallMs = 30000;

#if defined(DISPLAY_V1_2)
  static constexpr const char* kBoardToken = "v1_2";
#else
  static constexpr const char* kBoardToken = "v1_1";
#endif

#if defined(LANG_ES_LA)
  static constexpr const char* kLangToken = "es";
#elif defined(LANG_FR)
  static constexpr const char* kLangToken = "fr";
#else
  static constexpr const char* kLangToken = "en";
#endif

// ----------------------------------------------------------------------------

static void configureClient(WiFiClientSecure& client) {
  client.setCACert(kOtaRootCAs);
}

// ----------------------------------------------------------------------------

bool OTA::isUpdateServerReachable() {
  // Heap-allocate WiFiClientSecure — its TLS context setup uses significant
  // stack even for failed connections, which overflows the 8 KB loopTask stack.
  WiFiClientSecure* client = new WiFiClientSecure();
  if (!client) return false;
  configureClient(*client);

  HTTPClient http;
  http.begin(*client, kOtaBaseUrl);
  http.setTimeout(5000);
  int code = http.sendRequest("HEAD");
  http.end();
  delete client;

  return code > 0 && code < 500;
}

// ----------------------------------------------------------------------------

OtaCheckResult OTA::checkAvailable(const String& channel) {
  OtaCheckResult result;

  String url = String(kOtaBaseUrl) + channel + "/manifest-"
               + kBoardToken + "-" + kLangToken + ".json";

  WiFiClientSecure* client = new WiFiClientSecure();
  if (!client) return result;
  configureClient(*client);

  HTTPClient http;
  http.begin(*client, url);
  http.setTimeout(5000);

  if (http.GET() != HTTP_CODE_OK) {
    http.end();
    delete client;
    return result;
  }

  // Stream-parse directly — avoids allocating the full body as a String.
  WiFiClient* stream = http.getStreamPtr();
  if (!stream) {
    http.end();
    delete client;
    return result;
  }

  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, *stream);
  http.end();
  delete client;

  if (err) return result;

  const char* ver = doc["version"];
  if (!ver || ver[0] == '\0') return result;

  result.remoteVersion   = ver;
  result.updateAvailable = result.remoteVersion != String(FW_VERSION);
  return result;
}

// ----------------------------------------------------------------------------

OtaDownloadResult OTA::download(const String& channel, OtaProgressFn progressCb) {
  OtaDownloadResult result;

  String url = String(kOtaBaseUrl) + channel + "/firmware-"
               + kBoardToken + "-" + kLangToken + ".bin";

  // Resolve the idle OTA partition — fails if the partition table has no OTA
  // slots (e.g. device still on the old factory layout).
  const esp_partition_t* target = esp_ota_get_next_update_partition(nullptr);
  if (!target) return result;

  WiFiClientSecure* client = new WiFiClientSecure();
  if (!client) return result;
  configureClient(*client);

  HTTPClient http;
  http.begin(*client, url);
  http.setTimeout(30000);

  if (http.GET() != HTTP_CODE_OK) {
    http.end();
    delete client;
    return result;
  }

  int contentLength = http.getSize();  // -1 = chunked / unknown

  // Reject before writing a single byte if the reported size already exceeds
  // the partition. Unknown size (-1) passes here and is caught by esp_ota_end
  // if the image turns out to be too large.
  if (contentLength > 0 && (size_t)contentLength > target->size) {
    http.end();
    delete client;
    result.partitionTooSmall = true;
    return result;
  }

  esp_ota_handle_t handle;
  if (esp_ota_begin(target, OTA_WITH_SEQUENTIAL_WRITES, &handle) != ESP_OK) {
    http.end();
    delete client;
    return result;
  }

  WiFiClient* stream = http.getStreamPtr();
  if (!stream) {
    esp_ota_abort(handle);
    http.end();
    delete client;
    return result;
  }

  // Static buffer keeps 4 KB off the loopTask stack. Safe: download() is
  // never called re-entrantly — it blocks the main loop for its duration.
  static uint8_t buf[4096];
  int      written     = 0;
  int      remaining   = contentLength;
  int      lastPct     = -1;
  uint32_t lastDataMs  = millis();

  while (http.connected() || stream->available() > 0) {
    int avail = stream->available();

    if (avail > 0) {
      lastDataMs = millis();
      int toRead = min(avail, (int)sizeof(buf));
      if (remaining > 0) toRead = min(toRead, remaining);
      int len = stream->readBytes(buf, toRead);
      if (len <= 0) break;

      if (esp_ota_write(handle, buf, len) != ESP_OK) {
        esp_ota_abort(handle);
        http.end();
        delete client;
        return result;
      }
      written += len;
      if (remaining > 0) {
        remaining -= len;
        if (remaining == 0) break;
      }
      if (progressCb && contentLength > 0) {
        int pct = (int)((int64_t)written * 100 / contentLength);
        if (pct != lastPct) {
          lastPct = pct;
          progressCb(pct);
        }
      }
    } else {
      if ((uint32_t)(millis() - lastDataMs) > kDownloadStallMs) {
        esp_ota_abort(handle);
        http.end();
        delete client;
        return result;
      }
      delay(1);
    }
  }

  http.end();
  delete client;

  // esp_ota_end validates the image (descriptor, SHA-256 if secure boot is
  // enabled). A truncated or corrupted binary will be rejected here. The
  // handle is always freed by esp_ota_end regardless of the return value,
  // so no separate abort is needed on failure.
  if (esp_ota_end(handle) != ESP_OK) return result;

  // Only mark the new partition as bootable after a clean validation.
  if (esp_ota_set_boot_partition(target) != ESP_OK) return result;

  result.success = true;
  return result;
}
