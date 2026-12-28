#ifndef _TOKENIZE_C_
#define _TOKENIZE_C_

#include "../tokenize.h"
#include <ctype.h>


TZ_Tokenizer tz_create(String_View str)
{
    TZ_Tokenizer t = {0};
    t.str = str;
    return t;
}


TZ_Savepoint tz_savepoint(TZ_Tokenizer *t)
{
    TZ_Savepoint sp = {0};
    sp.offset = t->offset;
    sp.line = t->current_line;
    sp.column = t->current_column;
    return sp;
}


TZ_Savepoint tz_token_savepoint(TZ_Tokenizer *t)
{
    TZ_Savepoint sp = {0};
    sp.offset = t->offset;
    sp.line = t->token_line;
    sp.column = t->token_column;
    return sp;
}


void tz_restore(TZ_Tokenizer *t, TZ_Savepoint sp)
{
    t->offset = sp.offset;
    t->current_line = sp.line;
    t->current_column = sp.column;
}


b8 tz_valid(TZ_Tokenizer *t)
{
    return t->str.data != NULL && t->offset < t->str.count;
}


char tz_consume_char(TZ_Tokenizer *t)
{
    if (!tz_valid(t)) return 0;
    t->current_column += 1;
    if (tz_peek_char(t) == '\n') {
        t->current_line += 1;
        t->current_column = 0;
    }
    t->offset += 1;
    return t->str.data[t->offset-1];
}


int tz_consume_n_char(TZ_Tokenizer *t, int n)
{
    for (int i = 0; i < n; i++) {
        if (!tz_consume_char(t)) return n - i;
    }
    return n;
}


b8 tz_skip_white_space(TZ_Tokenizer *t)
{
    while (tz_valid(t) && isspace(tz_peek_char(t))) {
        if (tz_peek_char(t) == '\n' && t->new_line_as_token) break;
        if (!tz_consume_char(t)) return false;
    }
    return true;
}


b8 isnum(char ch)
{
    return '0' <= ch && ch <= '9';
}


/*
    a..z,A..Z,_ => Ident
    0..9        => Int
    rest ascii  => Spec
    rest        => None
*/
static TZ_Token_Type predict_token_type_by_start_char(TZ_Tokenizer *t, char ch)
{
    if (ch == '\n' && t->new_line_as_token) return TZ_Token_Type_NL;
    if (isalpha(ch) || ch == '_')           return TZ_Token_Type_Ident;
    if (isnum(ch))                          return TZ_Token_Type_Int;
    if (isascii(ch))                        return TZ_Token_Type_Spec;
    return TZ_Token_Type_None;
}


b8 tz_next(TZ_Tokenizer *t, TZ_Token *token)
{
    if (!tz_skip_white_space(t)) return false;

    *token = (TZ_Token){0};
    token->str = sv_from_parts(t->str.data + t->offset, 1);

    t->token_line = t->current_line;
    t->token_column = t->current_column;

    char ch = tz_consume_char(t);
    if (!ch) return false;

    switch (predict_token_type_by_start_char(t, ch)) {
        case TZ_Token_Type_Ident: {
            token->type = TZ_Token_Type_Ident;
            while (tz_valid(t) && (isalnum(tz_peek_char(t)) || tz_peek_char(t) == '_')) {
                token->str.count += 1;
                if (!tz_consume_char(t)) break;
            }
        } break;

        case TZ_Token_Type_Int: {
            token->type = TZ_Token_Type_Int;
            while (tz_valid(t)) {
                if (!isnum(tz_peek_char(t))) {
                    break;
                }
                if (!tz_consume_char(t)) break;
                token->str.count += 1;
            }
        } break;

        case TZ_Token_Type_Spec: {
            token->type = TZ_Token_Type_Spec;
        } break;

        case TZ_Token_Type_NL: {
            token->type = TZ_Token_Type_NL;
        } break;

        default: {
            token->str.data = NULL;
            token->str.count = 0;
            token->type = TZ_Token_Type_None;
            return false;
        }
    }

    return true;
}


char tz_peek_char(TZ_Tokenizer *t)
{
    if (!tz_valid(t)) return 0;
    return t->str.data[t->offset];
}


b8 tz_expect_char_opt(TZ_Tokenizer *t, char ch, TZ_Expect_Opt opt)
{
    if (opt.skip_ws) {
        if (!tz_skip_white_space(t)) return false;
    }
    if (tz_peek_char(t) == ch) {
        return tz_consume_char(t);
    } else {
        return false;
    }
}


b8 tz_expect_str_opt(TZ_Tokenizer *t, String_View sv, TZ_Expect_Opt opt)
{
    if (opt.skip_ws) {
        if (!tz_skip_white_space(t)) return false;
    }
    if (sv.count > t->str.count - t->offset) return false;
    String_View sv2 = sv_from_parts(t->str.data + t->offset, sv.count);
    if (sv_cmp(sv2, sv) == 0) {
        tz_consume_n_char(t, sv.count);
        return true;
    } else {
        return false;
    }
}


const char *tz_token_type_name(TZ_Token_Type type)
{
    switch (type) {
        case TZ_Token_Type_Ident:  return "Ident";
        case TZ_Token_Type_Int:    return "Int";
        case TZ_Token_Type_Spec:   return "Spec";
        case TZ_Token_Type_NL:     return "New line";
        case TZ_Token_Type_None:   return "None";
        case _TZ_Token_Type_Count: break;
    }
    return "UNKNOWN";
}

#endif // _TOKENIZE_C_
