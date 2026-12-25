#ifndef _TOKENIZE_H_
#define _TOKENIZE_H_

#include "ints.h"
#include "strings.h"

typedef enum {
    Token_Type_None,
    Token_Type_Ident,
    Token_Type_Int,
    Token_Type_Float, // TODO: Remove float type
    Token_Type_Spec,
    Token_Type_Count,
} Token_Type;

typedef struct {
    String_View str;
    isize offset;
    isize current_line;
    isize current_column;
    isize token_line;
    isize token_column;
} Tokenizer;


typedef struct {
    String_View str;
    Token_Type type;
} Token;


Tokenizer tz_create(String_View str);

bool tz_next(Tokenizer *t, Token *token);
b8 tz_expect_ch(Tokenizer *t, char ch);
b8 tz_expect_str(Tokenizer *t, String_View sv);

// Returns true if was able to consume char, otherwise false.
bool tz_consume_char(Tokenizer *t);

// Returns char count that was accually consumed.
int tz_consume_n_char(Tokenizer *t, int n);

const char *tz_token_type_name(Token_Type type);

#ifdef TOKENIZE_IMPLEMENTATION
#include "src/tokenize.c"
#endif // TOKENIZE_IMPLEMENTATION


#endif // _TOKENIZE_H_
