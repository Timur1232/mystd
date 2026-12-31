#include "tokenize.h"

#include <ctype.h>
#include <string.h>

#include "strings.h"
#include "util.h"


TZ_Tokenizer tz_create_opt(String_View str, TZ_Create_Opt opt)
{
    TZ_Tokenizer t = {0};
    t.str = str;
    t.new_line_as_token = opt.new_line_as_tokens;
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
    if (tz_is_decnum(ch))                          return TZ_Token_Type_Int;
    if (isascii(ch))                        return TZ_Token_Type_Spec;
    return TZ_Token_Type_None;
}


b8 tz_next_atom_opt(TZ_Tokenizer *t, TZ_Not_Skip_Ws_Opt opt)
{
    b8 result = true;

    if (!opt.dont_skip_ws) if (!tz_skip_white_space(t)) return false;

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
                if (!tz_is_decnum(tz_peek_char(t))) {
                    break;
                }
                integer *= 10;
                integer += tz_consume_char(t) - '0';
                token.str.count += 1;
            }
            token.variant.number.variant.integer = integer;
            token.variant.number.type = TZ_Number_Type_Int;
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
    return result;
}


TZ_Token_Type tz_peek_atom_opt(TZ_Tokenizer *t, TZ_Not_Skip_Ws_Opt opt)
{
    TZ_Token_Type res = TZ_Token_Type_None;
    TZ_Savepoint sp = tz_savepoint(t);
    if (tz_next_atom_opt(t, opt)) res = t->current_token.type;
    tz_restore(t, sp);
    return res;
}


char tz_peek_char(TZ_Tokenizer *t)
{
    if (!tz_valid(t)) return 0;
    return t->str.data[t->offset];
}


b8 tz_expect_char_opt(TZ_Tokenizer *t, char ch, TZ_Skip_Ws_Opt opt)
{
    b8 result = true;
    TZ_Savepoint sp = tz_savepoint(t);
    if (opt.skip_ws) {
        if (!tz_skip_white_space(t)) return_defer(false);
    }
    if (tz_peek_char(t) == ch) {
        tz_consume_char(t);
        return_defer(true);
    } else {
        return_defer(false);
    }

defer:
    if (!result) {
        tz_restore(t, sp);
    }
    return result;
}


b8 tz_expect_str_opt(TZ_Tokenizer *t, String_View sv, TZ_Skip_Ws_Opt opt)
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


b8 tz_expect_atom_opt(TZ_Tokenizer *t, TZ_Token_Type type, TZ_Not_Skip_Ws_Opt opt)
{
    TZ_Savepoint sp = tz_savepoint(t);
    tz_next_atom_opt(t, opt);
    if (t->current_token.type != type) {
        tz_restore(t, sp);
        return false;
    }
    return true;
}


b8 tz_expect_atom_ident_opt(TZ_Tokenizer *t, TZ_Not_Skip_Ws_Opt opt)
{
    return tz_expect_atom_opt(t, TZ_Token_Type_Ident, opt);
}


b8 tz_expect_atom_int_opt(TZ_Tokenizer *t, TZ_Not_Skip_Ws_Opt opt)
{
    return tz_expect_atom_opt(t, TZ_Token_Type_Int, opt);
}


b8 tz_expect_atom_spec_opt(TZ_Tokenizer *t, TZ_Not_Skip_Ws_Opt opt)
{
    return tz_expect_atom_opt(t, TZ_Token_Type_Spec, opt);
}


b8 tz_expect_new_line(TZ_Tokenizer *t)
{
    assert(t->new_line_as_token);
    return tz_expect_atom(t, TZ_Token_Type_NL);
}


b8 tz_expect_quoted_string_opt(TZ_Tokenizer *t, TZ_Quoted_Opt opt)
{
    b8 result = true;
    TZ_Savepoint sp = tz_savepoint(t);

    if (!opt.dont_skip_ws) {
        if (!tz_skip_white_space(t)) return_defer(false);
    }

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

    result = true;

defer:
    if (!result) {
        tz_restore(t, sp);
    }
    return result;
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


b8 tz_is_decnum(char ch)
{
    return '0' <= ch && ch <= '9';
}


b8 tz_is_hexnum(char ch)
{
    ch = tolower(ch);
    return tz_is_decnum(ch) || ('a' <= ch && ch <= 'f');
}


b8 tz_is_octnum(char ch)
{
    return '0' <= ch && ch <= '7';
}


b8 tz_is_binnum(char ch)
{
    return ch == '1' || ch == '0';
}


int tz_char_digit_value(char digit)
{
    if (!tz_is_hexnum(digit)) return -1;
    if (tz_is_decnum(digit)) return digit - '0';
    return digit - 'a' + 10;
}


b8 tz_expect_integer_opt(TZ_Tokenizer *t, TZ_Integer_Opt opt)
{
    b8 result = true;

    TZ_Savepoint sp = tz_savepoint(t);

    if (!opt.dont_skip_ws) {
        if (!tz_skip_white_space(t)) return_defer(false);
    }

    int num = 0;
    String_View int_str = {0};
    int_str.data = t->str.data + t->offset;
    int_str.count = 0;

    b8 negative = false;

    TZ_Savepoint token_pos = tz_savepoint(t);

    if (tz_peek_char(t) == '-') {
        tz_consume_char(t);
        int_str.count += 1;
        negative = true;
    }
    if (!tz_is_hexnum(tz_peek_char(t))) return_defer(false);

    int base = 10;
    b8 (*is_num)(char) = tz_is_decnum;
    if (opt.base) *opt.base = TZ_Integer_Base_Decimal;

    if (tz_peek_char(t) == '0') {
        tz_consume_char(t);
        int_str.count += 1;
        switch (tz_peek_char(t)) {
            case 'x': {
                is_num = tz_is_hexnum;
                base = 16;
                if (opt.base) *opt.base = TZ_Integer_Base_Hex;
            } break;

            case 'o': {
                is_num = tz_is_octnum;
                base = 8;
                if (opt.base) *opt.base = TZ_Integer_Base_Octal;
            } break;

            case 'b': {
                is_num = tz_is_binnum;
                base = 2;
                if (opt.base) *opt.base = TZ_Integer_Base_Bin;
            } break;
        }
        if (base != 10) {
            tz_consume_char(t);
            int_str.count += 1;
        }
    }

    while (is_num(tz_peek_char(t))) {
        int_str.count += 1;
        num *= base;
        num += tz_char_digit_value(tz_peek_char(t));
        tz_consume_char(t);
    }

    if (negative) num = -num;

    t->current_token.type = TZ_Token_Type_Number;
    t->current_token.str = int_str;
    t->current_token.variant.number.type = TZ_Number_Type_Int;
    t->current_token.variant.number.variant.integer = num;

    t->token_line = token_pos.line;
    t->token_column = token_pos.column;

defer:
    if (!result) {
        tz_restore(t, sp);
    }
    return result;
}


// Normal:
//     69.420
//     .420
//     69.
//
// Scientific:
//     6.7e1
//     6e7
//     .6e7
//
// All can be negative (-). Exponent in scientific notation can be also negative.
// Integers also can be interpret as floats.
b8 tz_expect_float_opt(TZ_Tokenizer *t, TZ_Float_Opt opt)
{
    b8 result = true;
    TZ_Savepoint sp = tz_savepoint(t);

    if (!opt.dont_skip_ws) {
        if (!tz_skip_white_space(t)) return_defer(false);
    }

    TZ_Savepoint token_pos = tz_savepoint(t);

    String_View str = sv_from_parts(t->str.data + t->offset, 0);
    float num = 0.0;
    if (opt.notation) *opt.notation = TZ_Float_Notation_Normal;

    if (tz_expect_integer(t, .dont_skip_ws = true)) {
        num = (float)t->current_token.variant.number.variant.integer;
        str.count += t->current_token.str.count;
    }

    if (tz_expect_char(t, '.')) {
        str.count += 1;
        if (tz_expect_atom_int(t, .dont_skip_ws = true)) {
            float fractional = (float)t->current_token.variant.number.variant.integer;
            while (fractional >= 1.0) {
                fractional /= 10.0;
            }
            num += fractional;
            str.count += t->current_token.str.count;
        }
    }

    if (tz_expect_char(t, 'e')) {
        if (opt.notation) *opt.notation = TZ_Float_Notation_Scientific;
        str.count += 1;
        if (tz_expect_integer(t, .dont_skip_ws = true)) {
            int exponent = t->current_token.variant.number.variant.integer;
            for (int i = 0; i < abs(exponent); i++) {
                if (exponent > 0) {
                    num *= 10;
                } else {
                    num /= 10;
                }
            }
            str.count += t->current_token.str.count;
        }
    }

    t->current_token.type = TZ_Token_Type_Number;
    t->current_token.str = str;
    t->current_token.variant.number.type = TZ_Number_Type_Float;
    t->current_token.variant.number.variant._float = num;

    t->token_line = token_pos.line;
    t->token_column = token_pos.column;

defer:
    if (!result) {
        tz_restore(t, sp);
    }
    return result;
}


b8 tz_expect_number_opt(TZ_Tokenizer *t, TZ_Number_Opt opt)
{
    if (tz_expect_integer(t, .dont_skip_ws = opt.dont_skip_ws, .base = opt.base)) return true;
    if (tz_expect_float(t, .dont_skip_ws = opt.dont_skip_ws, .notation = opt.notation)) return true;
    return false;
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
        case TZ_Token_Type_Number:   return "Number";
        case _TZ_Token_Type_Count: break;
    }
    return "UNKNOWN";
}


const char *tz_integer_base_str(TZ_Integer_Base base)
{
    switch (base) {
        case TZ_Integer_Base_Decimal: return "Decimal";
        case TZ_Integer_Base_Hex:     return "Hex";
        case TZ_Integer_Base_Octal:   return "Octal";
        case TZ_Integer_Base_Bin:     return "Bin";
    }
    return "UNKNOWN";
}


const char *tz_float_notation_str(TZ_Float_Notation notation)
{
    switch (notation) {
        case TZ_Float_Notation_Normal:     return "Normal";
        case TZ_Float_Notation_Scientific: return "Scientific";
    }
    return "UNKNOWN";
}
