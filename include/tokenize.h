// TODO: Add helper functions to parse strings, floats, integers like 0xffff and other popular constructs that would make parsing easier. Also it would be cool to have expect functions for them too.

#ifndef _TOKENIZE_H_
#define _TOKENIZE_H_

#include <stdio.h>

#include "strings.h"
#include "ints.h"


typedef enum {
    // Atomic tokens.
    TZ_Token_Type_None = 0,
    TZ_Token_Type_Ident,
    TZ_Token_Type_Int,          // NOTE: Atomic int is just sequence of arabic numbers. Integers like 0xFF, 0b010001 or 0o1634 is not atomic.
    TZ_Token_Type_Spec,
    TZ_Token_Type_NL,           // Will be parsed by `tz_next_atom` only if `new_line_as_token` is set to true.

    // Compound token that consist of atomic tokes listed above.
    // Can be used for custom complex tokens.
    TZ_Token_Type_Compound,

    // General number token. Not atomic.
    TZ_Token_Type_Number,

    _TZ_Token_Type_Count,
} TZ_Token_Type;

const char *tz_token_type_name(TZ_Token_Type type);


typedef enum {
    TZ_Number_Type_Int,
    TZ_Number_Type_Float,
} TZ_Number_Type;

typedef struct {
    TZ_Number_Type type;
    union {
        int integer;
        float _float;
    } variant;
} TZ_Number;


// All token types will be stored in str as text.
// Int, Number and Spec tokens additinally parsed and stored in corresponding variant.
typedef struct {
    TZ_Token_Type type;
    String_View str;
    union {
        TZ_Number number;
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

typedef struct {
    b8 new_line_as_tokens;
} TZ_Create_Opt;

// Create Tokenizer with provided string.
TZ_Tokenizer tz_create_opt(String_View str, TZ_Create_Opt opt);
#define tz_create(str, ...) tz_create_opt(str, (TZ_Create_Opt){__VA_ARGS__})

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

typedef struct {
    b8 dont_skip_ws;
} TZ_Not_Skip_Ws_Opt;

typedef struct {
    b8 skip_ws;
} TZ_Skip_Ws_Opt;

// Get next atomic token. Will skip whitespace and consumes `current_token.str.count` bytes.
// Returs false if unable to get next token (reached the end of str).
// If new_line_as_token is set to true, then '\n' will be interpreted as separate atomic token.
b8 tz_next_atom_opt(TZ_Tokenizer *t, TZ_Not_Skip_Ws_Opt opt);
#define tz_next_atom(t, ...) tz_next_atom_opt(t, (TZ_Not_Skip_Ws_Opt){__VA_ARGS__})

// Peek next atomic token type. Doesn't consume it.
TZ_Token_Type tz_peek_atom_opt(TZ_Tokenizer *t, TZ_Not_Skip_Ws_Opt opt);
#define tz_peek_atom(t, ...) tz_peek_atom_opt(t, (TZ_Not_Skip_Ws_Opt){__VA_ARGS__})

// Consume single char (including whitespace) and advance the tokenizer.
// If was able to consume char, then returns consumed char, otherwise returns zero (0).
char tz_consume_char(TZ_Tokenizer *t);

// Returns current char. Doesn't consumes it. Doesn't skip whitespace.
char tz_peek_char(TZ_Tokenizer *t);

// Consumes n chars (including whitespace).
// Returns char count that was accually consumed.
int tz_consume_n_char(TZ_Tokenizer *t, int n);

// Check if passed char is there. If it is, then consumes it and returns true, otherwise doesn't do anything and returns false.
// Doesn't skip whitespace by default. If skip_ws is set to true, then first skips whitespace and then checks for char.
b8 tz_expect_char_opt(TZ_Tokenizer *t, char ch, TZ_Skip_Ws_Opt opt);
#define tz_expect_char(t, ch, ...) tz_expect_char_opt(t, ch, (TZ_Skip_Ws_Opt){__VA_ARGS__})

// Check if passed string is there. If it is, then consumes it and returns true, otherwise doesn't do anything and returns false.
// Doesn't skip whitespace by default. If skip_ws is set to true, then first skips whitespace and then checks for string.
b8 tz_expect_str_opt(TZ_Tokenizer *t, String_View sv, TZ_Skip_Ws_Opt opt);
#define tz_expect_str(t, sv, ...) tz_expect_str_opt(t, sv, (TZ_Skip_Ws_Opt){__VA_ARGS__})

b8 tz_is_decnum(char ch);
b8 tz_is_hexnum(char ch);
b8 tz_is_octnum(char ch);
b8 tz_is_binnum(char ch);


// Return string view of current line.
String_View tz_current_line(TZ_Tokenizer *t);

// Return string view of a line on savepoint.
String_View tz_savepoint_line(TZ_Tokenizer *t, TZ_Savepoint sp);


// Check if atomic token is there. If yes, then consume it (token is in current_token) and return true, otherwise return false.
b8 tz_expect_atom_opt(TZ_Tokenizer *t, TZ_Token_Type type, TZ_Not_Skip_Ws_Opt opt);
#define tz_expect_atom(t, type, ...) tz_expect_atom_opt(t, type, (TZ_Not_Skip_Ws_Opt){__VA_ARGS__})

// Check if ident token is there and consume it.
b8 tz_expect_atom_ident_opt(TZ_Tokenizer *t, TZ_Not_Skip_Ws_Opt opt);
#define tz_expect_atom_ident(t, ...) tz_expect_atom_ident_opt(t, (TZ_Not_Skip_Ws_Opt){__VA_ARGS__})

// Check if int atom token is there and consume it.
// Unlike `tz_expect_integer` doesn't support integers written like that: 0xFF, 0b01001, 0o362.
// Atomic int is just sequence of arabic numbers.
b8 tz_expect_atom_int_opt(TZ_Tokenizer *t, TZ_Not_Skip_Ws_Opt opt);
#define tz_expect_atom_int(t, ...) tz_expect_atom_int_opt(t, (TZ_Not_Skip_Ws_Opt){__VA_ARGS__})

// Check if spec token is there and consume it.
b8 tz_expect_atom_spec_opt(TZ_Tokenizer *t, TZ_Not_Skip_Ws_Opt opt);
#define tz_expect_atom_spec(t, ...) tz_expect_atom_spec_opt(t, (TZ_Not_Skip_Ws_Opt){__VA_ARGS__})

// Check if NL token is there and consume it.
// Make sense only when new_line_as_token is true.
b8 tz_expect_new_line(TZ_Tokenizer *t);


typedef enum {
    TZ_Integer_Base_Decimal,
    TZ_Integer_Base_Hex,
    TZ_Integer_Base_Octal,
    TZ_Integer_Base_Bin,
} TZ_Integer_Base;

const char *tz_integer_base_str(TZ_Integer_Base base);

typedef struct {
    TZ_Integer_Base *base;  // Writes parsed integer base.
    b8 dont_skip_ws;
} TZ_Integer_Opt;

// Check if integer token is there and consume it.
// Unlike `tz_expect_atom_int` it supports integers written like that: 0xFF, 0b01001, 0o362.
// `current_token.type` is `TZ_Token_Type_Int` and the number is stored in `current_token.variant.number.variant.integer` (I know that it looks stupid but it is what it is).
b8 tz_expect_integer_opt(TZ_Tokenizer *t, TZ_Integer_Opt opt);
#define tz_expect_integer(t, ...) tz_expect_integer_opt(t, (TZ_Integer_Opt){__VA_ARGS__})


typedef enum {
    TZ_Float_Notation_Normal,
    TZ_Float_Notation_Scientific,
} TZ_Float_Notation;

const char *tz_float_notation_str(TZ_Float_Notation notation);

typedef struct {
    TZ_Float_Notation *notation;    // Writes parsed float notation if not nil.
    b8 dont_skip_ws;
} TZ_Float_Opt;

// Check if float token is there and consume it.
b8 tz_expect_float_opt(TZ_Tokenizer *t, TZ_Float_Opt opt);
#define tz_expect_float(t, ...) tz_expect_float_opt(t, (TZ_Float_Opt){__VA_ARGS__})

typedef struct {
    TZ_Integer_Base *base;          // Writes parsed integer base.
    TZ_Float_Notation *notation;    // Writes parsed float notation if not nil.
    b8 dont_skip_ws;
} TZ_Number_Opt;

// Either integer or float.
b8 tz_expect_number_opt(TZ_Tokenizer *t, TZ_Number_Opt opt);
#define tz_expect_number(t, ...) tz_expect_number_opt(t, (TZ_Number_Opt){__VA_ARGS__})


typedef struct {
    const char *quotes_set;     // Quotes set to match against. If set to nil, then uses default: ', ", `.
    char *quote;                // Writes parsed quote from passedd set or default ones.
    b8 dont_skip_ws;
} TZ_Quoted_Opt;

// Expect quoted string. Default quotes: ', ", `.
// If opt.quote is not nil, then writes what quote was parsed.
b8 tz_expect_quoted_string_opt(TZ_Tokenizer *t, TZ_Quoted_Opt opt);
#define tz_expect_quoted_string(t, ...) tz_expect_quoted_string_opt(t, (TZ_Quoted_Opt){__VA_ARGS__})


#endif // _TOKENIZE_H_
