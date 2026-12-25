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
