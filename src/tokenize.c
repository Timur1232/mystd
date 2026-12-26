#ifndef _TOKENIZE_C_
#define _TOKENIZE_C_

#include "../tokenize.h"
#include <ctype.h>


Tokenizer tz_create(String_View str)
{
    Tokenizer t = {0};
    t.str = str;
    return t;
}


b8 tz_valid(Tokenizer *t)
{
    return t->offset < t->str.count;
}


char tz_consume_char(Tokenizer *t)
{
    if (!tz_valid(t)) return 0;
    t->current_column += 1;
    if (t->str.data[t->offset] == '\n') {
        t->current_line += 1;
        t->current_column = 0;
    }
    t->offset += 1;
    return t->str.data[t->offset-1];
}


int tz_consume_n_char(Tokenizer *t, int n)
{
    for (int i = 0; i < n; i++) {
        if (!tz_consume_char(t)) return n - i;
    }
    return n;
}


b8 tz_skip_white_space(Tokenizer *t)
{
    while (t->str.count > t->offset && isspace(t->str.data[t->offset])) {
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
*/
Token_Type predict_token_type_by_start_char(char ch)
{
    if (isalpha(ch) || ch == '_') return Token_Type_Ident;
    if (isnum(ch))                return Token_Type_Int;
    if (isascii(ch))              return Token_Type_Spec;
    return Token_Type_None;
}


b8 tz_next(Tokenizer *t, Token *token)
{
    if (!tz_skip_white_space(t)) return false;

    *token = (Token){0};
    token->str = sv_from_parts(t->str.data + t->offset, 1);

    t->token_line = t->current_line;
    t->token_column = t->current_column;

    char ch = t->str.data[t->offset];
    if (!tz_consume_char(t)) return false;

    switch (predict_token_type_by_start_char(ch)) {
        case Token_Type_Ident: {
            token->type = Token_Type_Ident;
            while (t->str.count > t->offset && (isalnum(t->str.data[t->offset]) || t->str.data[t->offset] == '_')) {
                token->str.count += 1;
                tz_consume_char(t);
            }
        } break;

        case Token_Type_Int: {
            token->type = Token_Type_Int;
            while (t->str.count > t->offset) {
                if (!isnum(t->str.data[t->offset])) {
                    break;
                }
                tz_consume_char(t);
                token->str.count += 1;
            }
        } break;

        case Token_Type_Spec: {
            token->type = Token_Type_Spec;
        } break;

        default: {
            token->str.data = NULL;
            token->str.count = 0;
            token->type = Token_Type_None;
            return false;
        }
    }

    return true;
}


char tz_peek_char(Tokenizer *t)
{
    return t->str.data[t->offset];
}


b8 tz_expect_char(Tokenizer *t, char ch)
{
    if (tz_peek_char(t) == ch) {
        tz_consume_char(t);
        return true;
    } else {
        return false;
    }
}


b8 tz_expect_str(Tokenizer *t, String_View sv)
{
    if (!tz_skip_white_space(t)) return false;
    if (sv.count > t->str.count - t->offset) return false;
    String_View sv2 = sv_from_parts(t->str.data + t->offset, sv.count);
    if (sv_cmp(sv2, sv) == 0) {
        tz_consume_n_char(t, sv.count);
        return true;
    } else {
        return false;
    }
}


const char *tz_token_type_name(Token_Type type)
{
    switch (type) {
    case Token_Type_Ident: return "Ident";
    case Token_Type_Int:   return "Int";
    case Token_Type_Spec:  return "Spec";
    case Token_Type_None:  return "None";
    default:               return "UNKNOWN";
    }
}

#endif // _TOKENIZE_C_
