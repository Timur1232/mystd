#ifndef _UTIL_H_
#define _UTIL_H_

typedef struct {
    const char *file;
    int line;
} Location;

#define CURRENT_LOCATION ((Location){.file = __FILE__, .line = __LINE__})

#define LOC_FMT "%s:%d"
#define LOC_ARG(loc) loc.file, loc.line

#endif // _UTIL_H_
