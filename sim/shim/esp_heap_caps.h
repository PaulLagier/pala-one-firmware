#ifndef SIM_ESP_HEAP_CAPS_H
#define SIM_ESP_HEAP_CAPS_H
#include <cstdlib>
#define MALLOC_CAP_8BIT (1 << 2)
#define MALLOC_CAP_EXEC (1 << 0)
#define MALLOC_CAP_INTERNAL (1 << 11)
inline void* heap_caps_malloc(size_t n, unsigned) { return std::malloc(n); }
inline void heap_caps_free(void* p) { std::free(p); }
inline size_t heap_caps_get_free_size(unsigned) { return 200 * 1024; }
inline size_t heap_caps_get_largest_free_block(unsigned) { return 100 * 1024; }
#endif
