#include <stdint.h>

struct pair { int32_t a; int32_t b; };
struct narrow { int32_t a; int16_t b; };
typedef struct { uint8_t type; int64_t count; } Event;
typedef struct { struct pair pos; float weight; } Body;
typedef struct { Body body; uint16_t tag; } Tagged;
