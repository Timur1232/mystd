#ifndef _STRINGS_C_
#define _STRINGS_C_

#include "../strings.h"

int sv_cmp(String_View sv1, String_View sv2)
{
    while (sv1.count > 0 && sv2.count > 0 && *sv1.data == *sv2.data) {
        sv1.data += 1;
        sv1.count -= 1;
        sv2.data += 1;
        sv2.count -= 1;
    }
    if (sv1.count == 0 && sv2.count == 0) return 0;
    if (sv1.count == 0)                   return -(*sv2.data);
    if (sv2.count == 0)                   return *sv1.data;
    return *sv1.data - *sv2.data;
}


String_View sv_clone(String_View sv, Allocator allocator)
{
    String_View cloned = {0};
    if (allocator.proc == NULL) return cloned;
    cloned.count = sv.count;
    char *data = allocator_alloc(allocator, sv.count);
    memcpy(data, sv.data, sv.count);
    cloned.data = data;
    return cloned;
}


void sv_destroy(String_View sv, Allocator allocator)
{
    allocator_free(allocator, (void*)sv.data);
}


#endif // _STRINGS_C_
