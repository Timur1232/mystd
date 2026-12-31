#ifndef _INI_CONFIG_H_
#define _INI_CONFIG_H_

#include <stdio.h>

#include "dynamic_array.h"
#include "allocator.h"
#include "strings.h"
#include "ints.h"


typedef enum {
    Ini_Value_Type_String,
    Ini_Value_Type_Int,
    Ini_Value_Type_Float,
} Ini_Value_Type;

typedef struct {
    Ini_Value_Type type;
    union {
        String_View string;
        int integer;
        float _float;
    } variant;
} Ini_Value;

typedef struct {
    String_View key;
    String_View value;
} Ini_Elem;

typedef struct {
    Dynamic_Array_Base base;
    Ini_Elem *elems;
    String_View name;
} Ini_Section;

typedef struct {
    Dynamic_Array_Base base;
    Ini_Section *sections;
} Ini_Config;


void ini_init(Ini_Config *ini, Allocator allocator);
void ini_destroy(Ini_Config *ini);

b8 ini_parse(Ini_Config *ini, String_View str, String_View file_name);

isize ini_find_section_index(Ini_Config *ini, String_View name);
isize ini_find_elem_index(Ini_Section *section, String_View key);
Ini_Section *ini_find_section(Ini_Config *ini, String_View name);
Ini_Elem *ini_find_elem(Ini_Section *section, String_View key);

b8 ini_load_from_file(Ini_Config *ini, FILE *file);
b8 ini_load_from_path(Ini_Config *ini, String_View path);


#endif // _INI_CONFIG_H_
