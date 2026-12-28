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


String_View sv_clone_loc(String_View sv, Allocator allocator, Location loc)
{
    String_View cloned = {0};
    cloned.count = sv.count;
    Allocator_Error err;
    char *data = allocator_alloc_loc(allocator, sv.count, loc, .err = &err);
    assert(err == Allocator_Error_None);
    memcpy(data, sv.data, sizeof(*sv.data) * sv.count);
    cloned.data = data;
    return cloned;
}


void sv_destroy_loc(String_View sv, Allocator allocator, Location loc)
{
    assert(allocator_free_loc(allocator, (void*)sv.data, loc) == Allocator_Error_None);
}


#endif // _STRINGS_C_
