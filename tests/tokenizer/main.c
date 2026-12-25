#define STRINGS_IMPLEMENTATION
#include "../../strings.h"
#define TOKENIZE_IMPLEMENTATION
#include "../../tokenize.h"

#include <stdio.h>

int main()
{
    String_View sv = SV_LIT("123 123.2 asdf _asdfSd323S 123.123.123.323 sl.df-s)(  \tsd\n.34");
    printf(SV_FMT"\n", SV_ARG(sv));
    Tokenizer t = tz_create(sv);

    printf("t.str.count = %d\n", t.str.count);

    Token token = {0};
    while (tz_next(&t, &token)) {
        printf("%d:%d: "SV_FMT" (%s)\n", t.token_line, t.token_column, SV_ARG(token.str), tz_token_type_name(token.type));
    }
}
