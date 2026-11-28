#ifndef SIM_ESP_TIMER_H
#define SIM_ESP_TIMER_H
#include <cstdint>
#include "sim_platform.h"
inline int64_t esp_timer_get_time() { return (int64_t)sim::sinceBootUs(); }
#endif
