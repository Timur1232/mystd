#define INI_IMPLEMENTATION
#define INI_DEPS_IMPLEMENTATION
#include "../../ini.h"

#include <stdio.h>

int main()
{
    Tracking_Allocator tracking_allocator_for_arena = {0};
    allocator_tracking_init(&tracking_allocator_for_arena, allocator_default());

    Allocator block_allocator = allocator_tracking(&tracking_allocator_for_arena);

    Arena_Allocator arena = {0};
    allocator_arena_init(&arena, block_allocator, 1024, CURRENT_LOCATION);

    Allocator arena_allocator = allocator_arena(&arena);

    Tracking_Allocator tracking_allocator = {0};
    allocator_tracking_init(&tracking_allocator, arena_allocator);

    Allocator allocator = allocator_tracking(&tracking_allocator);

    Ini_Config ini = {0};
    ini_init(&ini, allocator);

    FILE *file = fopen("config.ini", "r");
    assert(file != NULL);

    fseek(file, 0, SEEK_END);
    usize file_size = ftell(file);
    rewind(file);

    Allocator_Error err;
    char *data = allocator_alloc(allocator, file_size, .err = &err);
    assert(err == Allocator_Error_None);
    fread(data, sizeof(char), file_size, file);

    fclose(file);

    if (!ini_parse(&ini, sv_from_parts(data, file_size), SV_LIT("config.ini"))) return 1;
    allocator_free(allocator, data);
    printf("\nsections count: %ld\n", ini.base.count);

    for (isize section_index = 0; section_index < ini.base.count; section_index++) {
        Ini_Section *section = ini.sections + section_index;
        printf("\n["SV_FMT"] size = %ld\n", SV_ARG(section->name), section->base.count);
        for (isize elem_index = 0; elem_index < section->base.count; elem_index++) {
            Ini_Elem *elem = section->elems + elem_index;
            printf(SV_FMT" = "SV_FMT"\n", SV_ARG(elem->key), SV_ARG(elem->value));
        }
    }

    // ini_destroy(&ini);
    allocator_free_all(allocator);
    allocator_arena_destroy(&arena, CURRENT_LOCATION);

    printf("==================================================\n");
    allocator_tracking_print_results(&tracking_allocator, stderr, true);
    printf("==================================================\n\n");

    allocator_tracking_print_results(&tracking_allocator_for_arena, stderr, true);

    allocator_tracking_destroy(&tracking_allocator);
}
