#ifndef SIM_PGMSPACE_H
#define SIM_PGMSPACE_H
#include <cstdint>
#include <cstring>
#define PROGMEM
#define PGM_P const char*
#define PSTR(s) (s)
#define pgm_read_byte(a) (*(const uint8_t*)(a))
#define pgm_read_word(a) (*(const uint16_t*)(a))
#define pgm_read_dword(a) (*(const uint32_t*)(a))
#define pgm_read_ptr(a) (*(void* const*)(a))
#define pgm_read_byte_near(a) pgm_read_byte(a)
#define memcpy_P memcpy
#define strlen_P strlen
#define strcmp_P strcmp
#define strncmp_P strncmp
#define strcpy_P strcpy
#define strncpy_P strncpy
#define sprintf_P sprintf
#define snprintf_P snprintf
#endif
