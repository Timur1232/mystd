#include "strings.h"
#include "dynamic_array.h"
#include "tokenize.h"

#include <stdio.h>

typedef struct {
    Dynamic_Array_Base base;
    TZ_Savepoint *items;
} Savepoints;

int main()
{
    String_View sv = SV_LIT("123 123.2 { asdf = @ bebebe bobobo @ _asdfSd323S # 123 0xFF 0b1001 0o427 69.67 .42 34. 1.6e2 # { 123.123.123.\n }323 {\n { sl.df-s()   \tsd\n } .34");
    printf("--------------------------------------------------\n");
    printf(SV_FMT"\n", SV_ARG(sv));
    printf("--------------------------------------------------\n");
    TZ_Tokenizer t = tz_create(sv);
    t.new_line_as_token = true;

    printf("t.str.count = %ld\n", t.str.count);

    String_View file_name = SV_LIT("aboba");

    // Let it leak! Oh, let it leak!
    Savepoints sps = {0};
    da_init_default(&sps);

    while (tz_next_atom(&t)) {
        TZ_Token token = t.current_token;
        if (token.type == TZ_Token_Type_Spec && token.variant.spec == '=') {
            char quote;
            assert(tz_expect_quoted_string(&t, .quotes_set = "*@%", .quote = &quote));
            printf(TZ_POS_FMT": Quoted string: %c"SV_FMT"%c\n", TZ_TOKEN_POS_ARG(&t, file_name), quote, SV_ARG(t.current_token.str), quote);
        } else if (token.type == TZ_Token_Type_Spec && token.variant.spec == '#') {
            printf("--------------------\n");
            printf("Parsing numbers:\n");
            TZ_Float_Notation notation;
            TZ_Integer_Base base;
            while (tz_expect_number(&t, .notation = &notation, .base = &base)) {
                switch (t.current_token.variant.number.type) {
                    case TZ_Number_Type_Int: {
                        printf("INT (%s): %d '"SV_FMT"'\n", tz_integer_base_str(base), t.current_token.variant.number.variant.integer, SV_ARG(token.str));
                    } break;

                    case TZ_Number_Type_Float: {
                        printf("FLOAT (%s): %f '"SV_FMT"'\n", tz_float_notation_str(notation), t.current_token.variant.number.variant._float, SV_ARG(token.str));
                    } break;
                }
                getchar();
            }
            printf("--------------------\n");
        } else if (token.type == TZ_Token_Type_Spec) {
            char ch = token.variant.spec;
            if (ch == '{') {
                TZ_Savepoint sp = tz_token_savepoint(&t);
                da_append(&sps, &sp);
            } else if (ch == '}') {
                da_pop(&sps);
            }
        } else {
            printf(TZ_POS_FMT": "SV_FMT" (%s)\n", TZ_TOKEN_POS_ARG(&t, file_name), SV_ARG(token.str), tz_token_type_name(token.type));
        }
    }

    if (sps.base.count > 0) {
        printf("\nFound unclosed curly braces:\n");
        for (isize i = 0; i < sps.base.count; i++) {
            printf(TZ_POS_FMT": Unclosed curly brace.\n", TZ_SP_POS_ARG(&sps.items[i], file_name));
            tz_print_savepoint_position(stdout, &t, sps.items[i]);
        }
    }
}
