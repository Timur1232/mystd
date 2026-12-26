#define TOKENIZE_IMPLEMENTATION
#define ALLOCATOR_IMPLEMENTATION
#define DA_IMPLEMENTATION
#define STRINGS_IMPLEMENTATION
#define BITS_IMPLEMENTATION

#define INI_IMPLEMENTATION
#include "../../ini.h"

#include <stdio.h>

int main()
{
    Allocator allocator = allocator_default();
    Ini_Config ini = {0};
    ini_init(&ini, allocator);

    FILE *file = fopen("config.ini", "r");
    assert(file != NULL);

    fseek(file, 0, SEEK_END);
    usize file_size = ftell(file);
    rewind(file);

    char *data = allocator_alloc(allocator, file_size);
    fread(data, sizeof(char), file_size, file);

    fclose(file);

    if (!ini_parse(&ini, sv_from_parts(data, file_size), SV_LIT("config.ini"))) return 1;
    printf("\nsections count: %ld\n", ini.base.count);

    for (isize section_index = 0; section_index < ini.base.count; section_index++) {
        Ini_Section *section = ini.items + section_index;
        printf("\n["SV_FMT"]\n", SV_ARG(section->name));
        for (isize elem_index = 0; elem_index < section->base.count; elem_index++) {
            Ini_Elem *elem = section->items + elem_index;
            printf(SV_FMT" = "SV_FMT"\n", SV_ARG(elem->key), SV_ARG(elem->value));
        }
    }
}
