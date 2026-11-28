#ifndef SIM_ESP_ATTR_H
#define SIM_ESP_ATTR_H
#define IRAM_ATTR
#define DRAM_ATTR
// RTC slow memory survives deep sleep. The runner snapshots this section
// before reloading the firmware and restores it after, like the device.
#if defined(__APPLE__)
#define RTC_DATA_ATTR __attribute__((section("__DATA,__rtc_data")))
#else
#define RTC_DATA_ATTR __attribute__((section("rtc_data")))
#endif
#define RTC_NOINIT_ATTR RTC_DATA_ATTR
#endif
