// TODO: 2. Add savepoints to save current tokenizer position to revert to or to point to in messages. E.g save state at opening brace and point to it if no closing brace was found.
// TODO: 3. Add helper functions to expect tokens.
// TODO: 4. Add helper functions to parse strings, floats, integers like 0xffff and other popular constructs that would make parsing easier. Also it would be cool to have expect functions for them too.

#ifndef _TOKENIZE_H_
#define _TOKENIZE_H_

#ifdef TOKENIZE_IMPLEMENTATION
#   define STRINGS_IMPLEMENTATION
#   define STRINGS_DEPS_IMPLEMENTATION
#   include "strings.h"
#endif // TOKENIZE_IMPLEMENTATION

#include "strings.h"
#include "ints.h"


typedef enum {
    TZ_Token_Type_None = 0,
    TZ_Token_Type_Ident,
    TZ_Token_Type_Int,
    TZ_Token_Type_Spec,
    TZ_Token_Type_NL,          // will be returned by tz_next only if new_line_as_token is set to true
    TZ_Token_Type__Count,
} TZ_Token_Type;


typedef struct {
    String_View str;
    isize offset;
    isize current_line;
    isize current_column;
    isize token_line;
    isize token_column;
    b8 new_line_as_token;
} TZ_Tokenizer;


typedef struct {
    isize offset;
    isize line;
    isize column;
} TZ_Savepoint;


typedef struct {
    String_View str;
    TZ_Token_Type type;
} TZ_Token;


// Use case:
// ```c
// printf(TZ_POS_FMT": blah blah error warning", TZ_TOKEN_POS_ARG(&t, file_name));
// ```
// Default ARG macro is 1-based -- 0-based are with suffix `_0B`.
#define TZ_POS_FMT SV_FMT":%ld:%ld"

#define TZ_TOKEN_POS_ARG(t, file_name) SV_ARG(file_name), ((t)->token_line+1), ((t)->token_column+1)
#define TZ_TOKEN_POS_ARG_0B(t, file_name) SV_ARG(file_name), (t)->token_line, (t)->token_column

#define TZ_SP_POS_ARG(sp, file_name) SV_ARG(file_name), ((sp)->line+1), ((sp)->column+1)
#define TZ_SP_POS_ARG_0B(sp, file_name) SV_ARG(file_name), (sp)->line, (sp)->column

TZ_Tokenizer tz_create(String_View str);

TZ_Savepoint tz_savepoint(TZ_Tokenizer *t);
TZ_Savepoint tz_token_savepoint(TZ_Tokenizer *t);
void tz_restore(TZ_Tokenizer *t, TZ_Savepoint sp);

// Check if state of tokenizer is valid for further parsing. False doesn't mean error - it means that tokenizer reached the end of str
b8 tz_valid(TZ_Tokenizer *t);

// Consumes whitespace. Returns true if tokenizer has something after consumed whitespace, otherwise false.
b8 tz_skip_white_space(TZ_Tokenizer *t);

// Get next token. Will skip whitespace and consumes `token.str.count` bytes.
b8 tz_next(TZ_Tokenizer *t, TZ_Token *token);

typedef struct {
    b8 skip_ws;
} TZ_Expect_Opt;

// Check if passed char is there. If it is, then consumes it and returns true, otherwise doesn't do anything and returns false. Doesn't skip whitespace.
b8 tz_expect_char_opt(TZ_Tokenizer *t, char ch, TZ_Expect_Opt opt);

#define tz_expect_char(t, ch, ...) tz_expect_char_opt(t, ch, (TZ_Expect_Opt){__VA_ARGS__})

// Check if passed string is there. If it is, then consumes it and returns true, otherwise doesn't do anything and returns false. Doesn't skip whitespace.
b8 tz_expect_str_opt(TZ_Tokenizer *t, String_View sv, TZ_Expect_Opt opt);

#define tz_expect_str(t, sv, ...) tz_expect_str_opt(t, sv, (TZ_Expect_Opt){__VA_ARGS__})

// If was able to consume char, then returns consumed char, otherwise returns zero (0).
char tz_consume_char(TZ_Tokenizer *t);

// Returns current char. Doesn't consumes it. Doesn't skip whitespace.
char tz_peek_char(TZ_Tokenizer *t);

// Returns char count that was accually consumed.
int tz_consume_n_char(TZ_Tokenizer *t, int n);

const char *tz_token_type_name(TZ_Token_Type type);

b8 isnum(char ch);


#ifdef TOKENIZE_IMPLEMENTATION
#include "src/tokenize.c"
#endif // TOKENIZE_IMPLEMENTATION

#endif // _TOKENIZE_H_
