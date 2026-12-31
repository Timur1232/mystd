#include "ini_config.h"

#include <string.h>

#include "tokenize.h"
#include "allocator.h"
#include "dynamic_array.h"
#include "strings.h"

void ini_init(Ini_Config *ini, Allocator allocator)
{
    *ini = (Ini_Config){0};
    ini->base = da_base_with_allocator(sizeof(*ini->sections), allocator);
}


void ini_destroy(Ini_Config *ini)
{
    Allocator ini_allocator = ini->base.allocator;
    if (ini_allocator.proc == NULL) ini_allocator = allocator_default();

    for (isize section_index = 0; section_index < ini->base.count; section_index++) {
        Ini_Section *section = &ini->sections[section_index];
        sv_destroy(section->name, ini_allocator);

        for (isize elem_index = 0; elem_index < section->base.count; elem_index++) {
            Ini_Elem *elem = &section->elems[elem_index];
            sv_destroy(elem->key, ini_allocator);
            sv_destroy(elem->value, ini_allocator);
        }

        da_free(section);
    }

    da_free(ini);
}


isize ini_find_section_index(Ini_Config *ini, String_View name)
{
    for (isize i = 0; i < ini->base.count; i++) {
        if (sv_cmp(ini->sections[i].name, name) == 0) {
            return i;
        }
    }
    return -1;
}


isize ini_find_elem_index(Ini_Section *section, String_View key)
{
    for (isize i = 0; i < section->base.count; i++) {
        if (sv_cmp(key, section->elems[i].key) == 0) {
            return i;
        }
    }
    return -1;
}


Ini_Section *ini_find_section(Ini_Config *ini, String_View name)
{
    isize i = ini_find_section_index(ini, name);
    if (i < 0) return NULL;
    return &ini->sections[i];
}


Ini_Elem *ini_find_elem(Ini_Section *section, String_View key)
{
    isize i = ini_find_elem_index(section, key);
    if (i < 0) return NULL;
    return &section->elems[i];
}


b8 ini_parse(Ini_Config *ini, String_View str, String_View file_name)
{
    Allocator allocator = ini->base.allocator;
    if (allocator.proc == NULL) {
        allocator = allocator_default();
        ini->base.allocator = allocator;
    }
    TZ_Tokenizer t = tz_create(str);

    String_View current_section_name = {0};
    isize current_section_index = -1;
    while (tz_valid(&t)) {
        t.new_line_as_token = false;

        if (tz_expect_char(&t, '[', .skip_ws = true)) { // Parse section name
            String_View section_name = {
                .count = 0,
                .data = t.str.data + t.offset,
            };

            t.new_line_as_token = true;

            b32 found = false;
            while (tz_next_atom(&t)) {
                if (t.current_token.type == TZ_Token_Type_Spec && t.current_token.variant.spec == ']') {
                    found = true;
                    break;
                } else if (t.current_token.type == TZ_Token_Type_NL) {
                    break;
                }
                section_name.count += t.current_token.str.count;
            }
            if (!found || section_name.count == 0) {
                fprintf(stderr, TZ_POS_FMT": Expected section header. Closed bracket ']' to found.\n", TZ_TOKEN_POS_ARG(&t, file_name));
                tz_print_token_position(stderr, &t);
                return false;
            }

            if (!tz_expect_new_line(&t)) {
                fprintf(stderr, TZ_POS_FMT": Expected new line after section header..\n", TZ_TOKEN_POS_ARG(&t, file_name));
                tz_print_token_position(stderr, &t);
                return false;
            }

            current_section_name = section_name;
            isize existing_section_index = ini_find_section_index(ini, section_name);
            if (existing_section_index < 0) {
                Ini_Section section = {0};
                section.base = da_base_with_allocator(sizeof(*section.elems), allocator);
                section.name = sv_clone(section_name, allocator);
                assert(section.name.data != NULL);
                current_section_index = ini->base.count;
                da_append(ini, &section);
            } else {
                current_section_index = existing_section_index;
            }
        } else if (tz_expect_atom_ident(&t)) { // Parse key & value
            TZ_Token key_token = t.current_token;
            if (!tz_expect_char(&t, '=', .skip_ws = true)) {
                fprintf(stderr, TZ_POS_FMT": Expected '=' after key.\n", TZ_TOKEN_POS_ARG(&t, file_name));
                tz_print_token_position(stderr, &t);
                return false;
            }

            Ini_Value value = {0};
            if (tz_expect_quoted_string(&t)) {
                value.type = Ini_Value_Type_String;
                value.variant.string = sv_clone(t.current_token.str, allocator);
            } else if (tz_expect_number(&t))

            if (!tz_next_atom(&t)) {
                fprintf(stderr, TZ_POS_FMT": Expected value.\n", TZ_TOKEN_POS_ARG(&t, file_name));
                tz_print_token_position(stderr, &t);
                return false;
            }
            // TZ_Token value_token = t.current_token;

            // String_View value = value_token.str;
            //
            // if (value_token.type == TZ_Token_Type_Spec && value_token.str.data[0] == '"') {
            //     value.data = value_token.str.data + 1;
            //     value.count = 0;
            //     for (char ch = tz_consume_char(&t); ch && ch != '"'; ch = tz_consume_char(&t)) {
            //         value.count += 1;
            //     }
            // } else if (value_token.type == TZ_Token_Type_Spec && value_token.str.data[0] == '.') {
            //     if (isnum(tz_peek_char(&t))) {
            //         tz_next_atom(&t);
            //         value_token = t.current_token;
            //         value.count += value_token.str.count;
            //     }
            // } else if (value_token.type == TZ_Token_Type_Int) {
            //     if (tz_expect_char(&t, '.')) {
            //         value.count += 1;
            //         if (isnum(tz_peek_char(&t))) {
            //             tz_next_atom(&t);
            //             value_token = t.current_token;
            //             value.count += value_token.str.count;
            //         }
            //     }
            // } else if (value_token.type != TZ_Token_Type_Ident) {
            //     fprintf(stderr, TZ_POS_FMT": WARNING: Unknown value format. Reading everything until EOL.\n", TZ_TOKEN_POS_ARG(&t, file_name));
            //     for (char ch = tz_consume_char(&t); ch && ch != '\n'; ch = tz_consume_char(&t)) {
            //         value.count += 1;
            //     }
            // }
            //
            // if (current_section_index < 0) {
            //     fprintf(stderr, TZ_POS_FMT": Section header not found for element.\n", TZ_TOKEN_POS_ARG(&t, file_name));
            //     return false;
            // }
            //
            // Ini_Section *current_section = &ini->sections[current_section_index];
            // isize existing_elem_index = ini_find_elem_index(current_section, key_token.str);
            // if (existing_elem_index >= 0) {
            //     Ini_Elem *elem = &current_section->elems[existing_elem_index];
            //     fprintf(stderr, TZ_POS_FMT": Element `"SV_FMT"."SV_FMT"` already exist. Replacing value.\n", TZ_TOKEN_POS_ARG(&t, file_name), SV_ARG(current_section_name), SV_ARG(elem->key));
            //     // TODO: Make sv_resize function to do this stuff
            //     String_View new_value = {0};
            //     new_value.data = allocator_resize(allocator, (void*)elem->value.data, value.count, elem->value.count);
            //     new_value.count = value.count;
            //     memcpy((void*)new_value.data, value.data, value.count);
            //     elem->value = new_value;
            //     assert(elem->value.data != NULL);
            // } else {
            //     Ini_Elem new_elem = {0};
            //     new_elem.key = sv_clone(key_token.str, allocator);
            //     assert(new_elem.key.data != NULL);
            //     new_elem.value = sv_clone(value, allocator);
            //     assert(new_elem.value.data != NULL);
            //     da_append(current_section, &new_elem);
            // }
        } else {
            fprintf(stderr, TZ_POS_FMT": Expected identifier as key or section header.\n", TZ_TOKEN_POS_ARG(&t, file_name));
            tz_print_token_position(stderr, &t);
            return false;
        }
    }

    return true;
}

b8 ini_load_from_file(Ini_Config *ini, FILE *file)
{
    (void)ini;
    (void)file;
    assert(0 && "ini_load_from_file not implemented");
}


b8 ini_load_from_path(Ini_Config *ini, String_View path)
{
    (void)ini;
    (void)path;
    assert(0 && "ini_load_from_path not implemented");
}
