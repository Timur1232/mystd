// TODO: Add helper functions to parse strings, floats, integers like 0xffff and other popular constructs that would make parsing easier. Also it would be cool to have expect functions for them too.

#ifndef _TOKENIZE_H_
#define _TOKENIZE_H_

#include <stdio.h>

#ifdef TOKENIZE_DEPS_IMPLEMENTATION
#   define STRINGS_IMPLEMENTATION
#   define STRINGS_DEPS_IMPLEMENTATION
#   include "strings.h"
#endif // TOKENIZE_DEPS_IMPLEMENTATION

#include "strings.h"
#include "ints.h"


typedef enum {
    // Atomic tokens
    TZ_Token_Type_None = 0,
    TZ_Token_Type_Ident,
    TZ_Token_Type_Int,
    TZ_Token_Type_Spec,
    TZ_Token_Type_NL,           // Will be returned by tz_next only if new_line_as_token is set to true.

    // Compound token that consist of atomic tokes listed above.
    // Can be used for custom complex tokens.
    TZ_Token_Type_Compound,

    _TZ_Token_Type_Count,
} TZ_Token_Type;

const char *tz_token_type_name(TZ_Token_Type type);


// All token types will be stored in str as text.
// Int and Spec tokens additinally parsed and stored in corresponding variant.
typedef struct {
    TZ_Token_Type type;
    String_View str;
    union {
        int integer;
        char spec;
    } variant;
} TZ_Token;

typedef struct {
    String_View str;
    isize offset;               // Current offset to str. Points right after parsed token.

    isize current_line;
    isize current_column;
    isize sol_offset;           // Offset to start of the line.

    // Token stuff.
    TZ_Token current_token;
    isize token_line;
    isize token_column;

    b8 new_line_as_token;
} TZ_Tokenizer;


typedef struct {
    isize offset;
    isize line;
    isize column;
    isize sol_offset;           // Offset to start of the line.
} TZ_Savepoint;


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

// Create Tokenizer with provided string.
TZ_Tokenizer tz_create(String_View str);

// Save current tokenizer position to restore or point to.
TZ_Savepoint tz_savepoint(TZ_Tokenizer *t);

// Save tokenizer position of the last parsed token.
TZ_Savepoint tz_token_savepoint(TZ_Tokenizer *t);

// Restore tokenizer to saved position.
void tz_restore(TZ_Tokenizer *t, TZ_Savepoint sp);

// Print current position for reporting.
// Example output (after parsing "int"):
// ```
//     int a = 5;
//        ^
// ```
void tz_print_position(FILE *file, TZ_Tokenizer *t);

// Print last token position for reporting.
// Example output (last token is Spec '='):
// ```
//     int a = 5;
//           ^
// ```
void tz_print_token_position(FILE *file, TZ_Tokenizer *t);

// Print savepoint position for reporting.
void tz_print_savepoint_position(FILE *file, TZ_Tokenizer *t, TZ_Savepoint sp);

// Check if state of tokenizer is valid for further parsing. False doesn't mean some error - it means that tokenizer reached the end of str
b8 tz_valid(TZ_Tokenizer *t);

// Consumes whitespace. Returns true if tokenizer has something after consumed whitespace, otherwise false.
// If new_line_as_token is set to true, then skipping is stopped on '\n'.
b8 tz_skip_white_space(TZ_Tokenizer *t);

// Get next atomic token. Will skip whitespace and consumes `current_token.str.count` bytes.
// Returs false if unable to get next token (reached the end of str).
// If new_line_as_token is set to true, then '\n' will be interpreted as separate atomic token.
b8 tz_next_atom(TZ_Tokenizer *t);

// Peek next atomic token type. Doesn't consume it.
TZ_Token_Type tz_peek_atom(TZ_Tokenizer *t);

// Consume single char (including whitespace) and advance the tokenizer.
// If was able to consume char, then returns consumed char, otherwise returns zero (0).
char tz_consume_char(TZ_Tokenizer *t);

// Returns current char. Doesn't consumes it. Doesn't skip whitespace.
char tz_peek_char(TZ_Tokenizer *t);

// Consumes n chars (including whitespace).
// Returns char count that was accually consumed.
int tz_consume_n_char(TZ_Tokenizer *t, int n);

typedef struct {
    b8 skip_ws;
} TZ_Expect_Opt;

// Check if passed char is there. If it is, then consumes it and returns true, otherwise doesn't do anything and returns false.
// Doesn't skip whitespace by default. If skip_ws is set to true, then first skips whitespace and then checks for char.
b8 tz_expect_char_opt(TZ_Tokenizer *t, char ch, TZ_Expect_Opt opt);
#define tz_expect_char(t, ch, ...) tz_expect_char_opt(t, ch, (TZ_Expect_Opt){__VA_ARGS__})

// Check if passed string is there. If it is, then consumes it and returns true, otherwise doesn't do anything and returns false.
// Doesn't skip whitespace by default. If skip_ws is set to true, then first skips whitespace and then checks for string.
b8 tz_expect_str_opt(TZ_Tokenizer *t, String_View sv, TZ_Expect_Opt opt);
#define tz_expect_str(t, sv, ...) tz_expect_str_opt(t, sv, (TZ_Expect_Opt){__VA_ARGS__})

b8 isnum(char ch);


// Return string view of current line.
String_View tz_current_line(TZ_Tokenizer *t);

// Return string view of a line on savepoint.
String_View tz_savepoint_line(TZ_Tokenizer *t, TZ_Savepoint sp);


// Check if atomic token is there. If yes, then consume it (token is in current_token) and return true, otherwise return false.
b8 tz_expect_atom(TZ_Tokenizer *t, TZ_Token_Type type);

// Check if ident token is there and consume it.
b8 tz_expect_ident(TZ_Tokenizer *t);

// Check if int token is there and consume it.
b8 tz_expect_int(TZ_Tokenizer *t);

// Check if spec token is there and consume it.
b8 tz_expect_spec(TZ_Tokenizer *t);

// Check if NL token is there and consume it.
// Make sense only when new_line_as_token is true.
b8 tz_expect_new_line(TZ_Tokenizer *t);


typedef struct {
    const char *quotes_set;     // Quotes set to match against. If set to nil, then uses default: ', ", `.
    char *quote;                // Writes parsed quote from passedd set or default ones.
} TZ_Quoted_Opt;

// Expect quoted string. Default quotes: ', ", `.
// If opt.quote is not nil, then writes what quote was parsed.
b8 tz_expect_quoted_string_opt(TZ_Tokenizer *t, TZ_Quoted_Opt opt);
#define tz_expect_quoted_string(t, ...) tz_expect_quoted_string_opt(t, (TZ_Quoted_Opt){__VA_ARGS__})


#ifdef TOKENIZE_IMPLEMENTATION
#include "src/tokenize.c"
#endif // TOKENIZE_IMPLEMENTATION

#endif // _TOKENIZE_H_
