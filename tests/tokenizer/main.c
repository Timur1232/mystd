#define ALLOCATOR_IMPLEMENTATION

#define STRINGS_IMPLEMENTATION
#include "../../strings.h"
#define TOKENIZE_IMPLEMENTATION
#include "../../tokenize.h"

#include <stdio.h>

int main()
{
    String_View sv = SV_LIT("123 123.2 asdf _asdfSd323S 123.123.123.323 sl.df-s)(  \tsd\n.34");
    printf(SV_FMT"\n", SV_ARG(sv));
    TZ_Tokenizer t = tz_create(sv);
    t.new_line_as_token = true;

    printf("t.str.count = %ld\n", t.str.count);

    String_View file_name = SV_LIT("aboba");

    TZ_Token token = {0};
    while (tz_next(&t, &token)) {
        printf(TZ_POS_FMT": "SV_FMT" (%s)\n", TZ_TOKEN_POS_ARG(&t, file_name), SV_ARG(token.str), tz_token_type_name(token.type));
    }
}
