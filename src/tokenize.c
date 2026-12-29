#ifndef _TOKENIZE_C_
#define _TOKENIZE_C_

#include "../tokenize.h"
#include "../util.h"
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
    sp.sol_offset = t->sol_offset;
    return sp;
}


TZ_Savepoint tz_token_savepoint(TZ_Tokenizer *t)
{
    TZ_Savepoint sp = {0};
    sp.offset = t->offset;
    sp.line = t->token_line;
    sp.column = t->token_column;
    sp.sol_offset = t->sol_offset;
    return sp;
}


void tz_restore(TZ_Tokenizer *t, TZ_Savepoint sp)
{
    t->offset = sp.offset;
    t->current_line = sp.line;
    t->current_column = sp.column;
    t->sol_offset = sp.sol_offset;
}


void tz_print_position(FILE *file, TZ_Tokenizer *t)
{
    String_View line = tz_current_line(t);
    fprintf(file, SV_FMT"\n", SV_ARG(line));
    fprintf(file, "%*s^\n", (int)t->current_column, "");
}


void tz_print_token_position(FILE *file, TZ_Tokenizer *t)
{
    String_View line = tz_current_line(t);
    fprintf(file, SV_FMT"\n", SV_ARG(line));
    fprintf(file, "%*s^\n", (int)t->token_column, "");
}


void tz_print_savepoint_position(FILE *file, TZ_Tokenizer *t, TZ_Savepoint sp)
{
    String_View line = tz_savepoint_line(t, sp);
    fprintf(file, SV_FMT"\n", SV_ARG(line));
    fprintf(file, "%*s^\n", (int)sp.column, "");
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
        t->sol_offset = t->offset + 1;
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


b8 tz_next_atom(TZ_Tokenizer *t)
{
    b8 ret = true;

    if (!tz_skip_white_space(t)) return false;

    t->current_token = (TZ_Token){0};
    TZ_Token token = {0};
    token.str = sv_from_parts(t->str.data + t->offset, 1);

    t->token_line = t->current_line;
    t->token_column = t->current_column;

    char ch = tz_consume_char(t);
    if (!ch) return false;

    switch (predict_token_type_by_start_char(t, ch)) {
        case TZ_Token_Type_Ident: {
            token.type = TZ_Token_Type_Ident;
            while (tz_valid(t) && (isalnum(tz_peek_char(t)) || tz_peek_char(t) == '_')) {
                token.str.count += 1;
                if (!tz_consume_char(t)) break;
            }
        } break;

        case TZ_Token_Type_Int: {
            token.type = TZ_Token_Type_Int;
            int integer = ch - '0';
            while (tz_valid(t)) {
                if (!isnum(tz_peek_char(t))) {
                    break;
                }
                integer *= 10;
                integer += tz_consume_char(t) - '0';
                token.str.count += 1;
            }
            token.variant.integer = integer;
        } break;

        case TZ_Token_Type_Spec: {
            token.type = TZ_Token_Type_Spec;
            token.variant.spec = ch;
        } break;

        case TZ_Token_Type_NL: {
            token.type = TZ_Token_Type_NL;
        } break;

        default: {
            token.str.count = 0;
            token.str.data = NULL;
            token.type = TZ_Token_Type_None;
            return_defer(false);
        }
    }

defer:
    t->current_token = token;
    return ret;
}


TZ_Token_Type tz_peek_atom(TZ_Tokenizer *t)
{
    TZ_Token_Type res = TZ_Token_Type_None;
    TZ_Savepoint sp = tz_savepoint(t);
    if (tz_next_atom(t)) res = t->current_token.type;
    tz_restore(t, sp);
    return res;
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


b8 tz_expect_atom(TZ_Tokenizer *t, TZ_Token_Type type)
{
    TZ_Savepoint sp = tz_savepoint(t);
    tz_next_atom(t);
    if (t->current_token.type != type) {
        tz_restore(t, sp);
        return false;
    }
    return true;
}


b8 tz_expect_ident(TZ_Tokenizer *t)
{
    return tz_expect_atom(t, TZ_Token_Type_Ident);
}


b8 tz_expect_int(TZ_Tokenizer *t)
{
    return tz_expect_atom(t, TZ_Token_Type_Int);
}


b8 tz_expect_spec(TZ_Tokenizer *t)
{
    return tz_expect_atom(t, TZ_Token_Type_Spec);
}


b8 tz_expect_new_line(TZ_Tokenizer *t)
{
    assert(t->new_line_as_token);
    return tz_expect_atom(t, TZ_Token_Type_NL);
}


b8 tz_expect_quoted_string_opt(TZ_Tokenizer *t, TZ_Quoted_Opt opt)
{
    b8 ret = true;
    TZ_Savepoint sp = tz_savepoint(t);

    if (!tz_skip_white_space(t)) return_defer(false);

    if (opt.quote) *opt.quote = 0;

    const char *quotes_set = opt.quotes_set;
    if (!quotes_set) quotes_set = "'\"`";

    isize quotes_count = strlen(quotes_set);

    if (!tz_next_atom(t)) return_defer(false);
    if (t->current_token.type != TZ_Token_Type_Spec) return_defer(false);

    char parsed_quote = t->current_token.variant.spec;
    char quote = 0;
    for (isize i = 0; i < quotes_count; i += 1) {
        if (quotes_set[i] == parsed_quote) {
            quote = parsed_quote;
            break;
        }
    }

    if (quote == 0) return_defer(false);

    TZ_Savepoint token_sp = tz_token_savepoint(t);

    isize start_offset = t->offset;

    bool found = false;
    for (char ch = tz_consume_char(t); ch; ch = tz_consume_char(t)) {
        if (ch == quote) {
            found = true;
            break;
        }
    }

    if (!found) return_defer(false);

    isize end_offset = t->offset - 1;
    String_View string = {0};
    string.count = end_offset - start_offset;
    string.data = t->str.data + start_offset;

    t->current_token.type = TZ_Token_Type_Compound;
    t->current_token.str = string;

    t->token_line = token_sp.line;
    t->token_column = token_sp.column;

    if (opt.quote) *opt.quote = quote;

    ret = true;

defer:
    if (!ret) {
        tz_restore(t, sp);
    }
    return ret;
}


String_View tz_current_line(TZ_Tokenizer *t)
{
    String_View line = {0};
    line.data = &t->str.data[t->sol_offset];
    for (isize i = t->offset; i < t->str.count; i++) {
        if (t->str.data[i] == '\n') break;
        line.count += 1;
    }
    return line;
}


String_View tz_savepoint_line(TZ_Tokenizer *t, TZ_Savepoint sp)
{
    String_View line = {0};
    line.data = &t->str.data[sp.sol_offset];
    for (isize i = sp.sol_offset; i < t->str.count; i++) {
        if (t->str.data[i] == '\n') break;
        line.count += 1;
    }
    return line;
}


const char *tz_token_type_name(TZ_Token_Type type)
{
    switch (type) {
        case TZ_Token_Type_Ident:    return "Ident";
        case TZ_Token_Type_Int:      return "Int";
        case TZ_Token_Type_Spec:     return "Spec";
        case TZ_Token_Type_NL:       return "New line";
        case TZ_Token_Type_None:     return "None";
        case TZ_Token_Type_Compound: return "Compound";
        case _TZ_Token_Type_Count: break;
    }
    return "UNKNOWN";
}

#endif // _TOKENIZE_C_
