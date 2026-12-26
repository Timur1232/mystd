#ifndef _INI_CONFIG_C_
#define _INI_CONFIG_C_

#include "../tokenize.h"
#include "../allocator.h"
#include "../dynamic_array.h"
#include "../strings.h"

#include "../ini.h"

void ini_init(Ini_Config *ini, Allocator allocator)
{
    *ini = (Ini_Config){0};
    ini->base = da_base_with_allocator(Ini_Section, allocator);
}


isize ini_find_section_index(Ini_Config *ini, String_View name)
{
    for (isize i = 0; i < ini->base.count; i++) {
        if (sv_cmp(ini->items[i].name, name) == 0) {
            return i;
        }
    }
    return -1;
}


isize ini_find_elem_index(Ini_Section *section, String_View key)
{
    for (isize i = 0; i < section->base.count; i++) {
        if (sv_cmp(key, section->items[i].key) == 0) {
            return i;
        }
    }
    return -1;
}


Ini_Section *ini_find_section(Ini_Config *ini, String_View name)
{
    isize i = ini_find_section_index(ini, name);
    if (i < 0) return NULL;
    return &ini->items[i];
}


Ini_Elem *ini_find_elem(Ini_Section *section, String_View key)
{
    isize i = ini_find_elem_index(section, key);
    if (i < 0) return NULL;
    return &section->items[i];
}


b8 ini_parse(Ini_Config *ini, String_View str, String_View file_name)
{
    Allocator allocator = ini->base.allocator;
    if (allocator.proc == NULL) {
        allocator = allocator_default();
        ini->base.allocator = allocator;
    }
    Tokenizer t = tz_create(str);
    String_View current_section_name = {0};
    isize current_section_index = -1;
    while (tz_valid(&t)) {
        if (!tz_skip_white_space(&t)) break;
        Token key_token = {0};
        if (tz_expect_char(&t, '[')) { // Parse section name
            String_View section_name = {
                .count = 0,
                .data = t.str.data + t.offset,
            };

            for (char ch = tz_consume_char(&t); ch && ch != ']'; ch = tz_consume_char(&t)) {
                if (ch == 0) {
                    fprintf(stderr, TZ_POS_FMT": Expected section name.\n", TZ_TOKEN_POS_ARG(&t, file_name));
                    return false;
                }
                section_name.count += 1;
            }

            if (section_name.count == 0) {
                fprintf(stderr, TZ_POS_FMT": Expected section name.\n", TZ_TOKEN_POS_ARG(&t, file_name));
                return false;
            }

            // printf("section_name = "SV_FMT"\n", SV_ARG(section_name));

            current_section_name = section_name;
            isize existing_section_index = ini_find_section_index(ini, section_name);
            if (existing_section_index < 0) {
                Ini_Section section = {0};
                section.base = da_base_with_allocator(Ini_Elem, allocator);
                section.name = sv_clone(section_name, allocator);
                assert(section.name.data != NULL);
                current_section_index = ini->base.count;
                da_append(ini, &section);
            } else {
                current_section_index = existing_section_index;
            }
        } else if (tz_next(&t, &key_token)) { // Parse key & value
            if (key_token.type != Token_Type_Ident) {
                fprintf(stderr, TZ_POS_FMT": Expected identifier as key, but found `"SV_FMT"`.\n", TZ_TOKEN_POS_ARG(&t, file_name), SV_ARG(key_token.str));
                return false;
            }
            tz_skip_white_space(&t);
            if (!tz_expect_char(&t, '=')) {
                fprintf(stderr, TZ_POS_FMT": Expected '=' after key.\n", TZ_TOKEN_POS_ARG(&t, file_name));
                return false;
            }

            Token value_token = {0};
            if (!tz_next(&t, &value_token)) {
                fprintf(stderr, TZ_POS_FMT": Expected value.\n", TZ_TOKEN_POS_ARG(&t, file_name));
                return false;
            }

            String_View value = value_token.str;

            if (value_token.type == Token_Type_Spec && value_token.str.data[0] == '"') {
                value.data = value_token.str.data + 1;
                value.count = 0;
                for (char ch = tz_consume_char(&t); ch && ch != '"'; ch = tz_consume_char(&t)) {
                    value.count += 1;
                }
            } else if (value_token.type == Token_Type_Spec && value_token.str.data[0] == '.') {
                if (isnum(tz_peek_char(&t))) {
                    tz_next(&t, &value_token);
                    value.count += value_token.str.count;
                }
            } else if (value_token.type == Token_Type_Int) {
                if (tz_expect_char(&t, '.')) {
                    value.count += 1;
                    if (isnum(tz_peek_char(&t))) {
                        tz_next(&t, &value_token);
                        value.count += value_token.str.count;
                    }
                }
            } else if (value_token.type != Token_Type_Ident) {
                fprintf(stderr, TZ_POS_FMT": WARNING: Unknown value format. Reading everything until EOL.\n", TZ_TOKEN_POS_ARG(&t, file_name));
                for (char ch = tz_consume_char(&t); ch && ch != '\n'; ch = tz_consume_char(&t)) {
                    value.count += 1;
                }
            }

            if (current_section_index < 0) {
                fprintf(stderr, TZ_POS_FMT": Section header not found for element.\n", TZ_TOKEN_POS_ARG(&t, file_name));
                return false;
            }

            Ini_Section *current_section = &ini->items[current_section_index];
            Ini_Elem *existing_elem = ini_find_elem(current_section, key_token.str);
            if (existing_elem != NULL) {
                fprintf(stderr, TZ_POS_FMT": Element `"SV_FMT"."SV_FMT"` already exist. Replacing value.\n", TZ_TOKEN_POS_ARG(&t, file_name), SV_ARG(current_section_name), SV_ARG(existing_elem->key));
                allocator_free(allocator, (void*)existing_elem->value.data);
                existing_elem->value = sv_clone(value, allocator);
                assert(existing_elem->value.data != NULL);
            } else {
                Ini_Elem new_elem = {0};
                new_elem.key = sv_clone(key_token.str, allocator);
                assert(new_elem.key.data != NULL);
                new_elem.value = sv_clone(value, allocator);
                assert(new_elem.value.data != NULL);
                da_append(current_section, &new_elem);
            }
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

#endif // _INI_CONFIG_C_
