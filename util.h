#ifndef _UTIL_H_
#define _UTIL_H_

#include "ints.h"

typedef struct {
    const char *file;
    const char *function;
    int line;
} Location;

#define CURRENT_LOCATION ((Location){.file = __FILE__, .function = __FUNCTION__, .line = __LINE__})

#define LOC_FMT "%s:%d (%s)"
#define LOC_ARG(loc) loc.file, loc.line, loc.function

uint align_formula(uint size, uint align);

#endif // _UTIL_H_
