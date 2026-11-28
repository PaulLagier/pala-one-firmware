#ifndef SIM_ESP_SYSTEM_H
#define SIM_ESP_SYSTEM_H
#include <cstdint>
#include "esp_random.h"
#include "esp_err.h"
#ifdef __cplusplus
extern "C" {
#endif
[[noreturn]] void esp_restart();
inline uint32_t esp_get_free_heap_size() { return 200 * 1024; }
#ifdef __cplusplus
}
#endif
#endif
