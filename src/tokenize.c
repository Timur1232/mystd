#include "../tokenize.h"
#include <ctype.h>

Tokenizer tz_create(String_View str)
{
    Tokenizer t = {0};
    t.str = str;
    return t;
}


bool tz_consume_char(Tokenizer *t)
{
    if (t->offset >= t->str.count) return false;
    t->current_column += 1;
    if (t->str.data[t->offset] == '\n') {
        t->current_line += 1;
        t->current_column = 0;
    }
    t->offset += 1;
    return true;
}


int tz_consume_n_char(Tokenizer *t, int n)
{
    for (int i = 0; i < n; i++) {
        if (!tz_consume_char(t)) return n - i;
    }
    return n;
}


bool skip_white_space(Tokenizer *t)
{
    while (t->str.count > t->offset && isspace(t->str.data[t->offset])) {
        if (!tz_consume_char(t)) return false;
    }
    return true;
}


bool isnum(char ch)
{
    return '0' <= ch && ch <= '9';
}


/*
    a..z,A..Z,_ => Ident
    0..9        => Int
    ascii       => Spec

    Possible floats:
        123.456 - can be determined after Int
        .456    - can be determined after Spec ('.')
        123.    - also after Int
*/
Token_Type predict_token_type_by_start_char(char ch)
{
    if (isalpha(ch) || ch == '_') return Token_Type_Ident;
    if (isnum(ch))                return Token_Type_Int;
    if (isascii(ch))              return Token_Type_Spec;
                                  return Token_Type_None;
}


// TODO: Instead of searching for dot, it would be better to leave only integer token and detecting floats or integers in different bases on user side by expecting different tokens.
void consume_number(Tokenizer *t, Token *token)
{
    while (t->str.count > t->offset) {
        if (t->str.data[t->offset] == '.') {
            if (token->type == Token_Type_Float) break;
            token->type = Token_Type_Float;
        } else if (!isnum(t->str.data[t->offset])) {
            break;
        }
        tz_consume_char(t);
        token->str.count += 1;
    }
}


bool tz_next(Tokenizer *t, Token *token)
{
    if (!skip_white_space(t)) return false;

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
            consume_number(t, token);
        } break;

        case Token_Type_Spec: {
            token->type = Token_Type_Spec;
            if (isnum(t->str.data[t->offset])) {
                token->type = Token_Type_Float;
                consume_number(t, token);
            }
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


// TODO: Make it consume char if it there
b8 tz_expect_ch(Tokenizer *t, char ch)
{
    if (!skip_white_space(t)) return false;
    return t->str.data[t->offset] == ch;
}


// TODO: Make it consume substring if it there
b8 tz_expect_str(Tokenizer *t, String_View sv)
{
    if (!skip_white_space(t)) return false;
    if (sv.count > t->str.count - t->offset) return false;
    String_View sv2 = sv_from_parts(t->str.data + t->offset, sv.count);
    return sv_cmp(sv2, sv);
}


const char *tz_token_type_name(Token_Type type)
{
    switch (type) {
    case Token_Type_Ident: return "Ident";
    case Token_Type_Int:   return "Int";
    case Token_Type_Float: return "Float";
    case Token_Type_Spec:  return "Spec";
    case Token_Type_None:  return "None";
    default:               return "UNKNOWN";
    }
}
