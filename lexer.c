/* lexer.c — Lexical Analyzer
 *
 * Converts raw source text into a stream of Token structs.
 * Handles: integer literals, identifiers, keywords (print),
 * operators (+  -  *  /  =), parentheses, semicolons.
 *
 * Error handling:
 *   - Unknown characters are reported with line number and skipped.
 *   - Identifiers truncated at 63 characters are warned.
 *   - Integer literals that overflow INT_MAX are warned.
 *
 * Usage:
 *   lexer_init(source_string);
 *   Token t = lexer_next();   // consume next token
 *   Token t = lexer_peek();   // look ahead without consuming
 */

#include "compiler.h"
#include <limits.h>

static const char *src_ptr;   /* current read position  */
static Token       peeked;    /* one-token lookahead buf */
static int         has_peek;  /* peeked token available? */
static int         line;      /* current source line     */

void lexer_init(const char *src)
{
    src_ptr  = src;
    has_peek = 0;
    line     = 1;
}

int lexer_line(void) { return line; }

/* Skip whitespace and single-line comments (// …) */
static void skip_whitespace(void)
{
    while (*src_ptr) {
        if (*src_ptr == '\n') {
            line++;
            src_ptr++;
        } else if (isspace((unsigned char)*src_ptr)) {
            src_ptr++;
        } else if (src_ptr[0] == '/' && src_ptr[1] == '/') {
            while (*src_ptr && *src_ptr != '\n')
                src_ptr++;
        } else {
            break;
        }
    }
}

static Token make_token(TokenType type, const char *lexeme, int val)
{
    Token t;
    t.type    = type;
    t.int_val = val;
    t.line    = line;
    strncpy(t.lexeme, lexeme, sizeof(t.lexeme) - 1);
    t.lexeme[sizeof(t.lexeme) - 1] = '\0';
    return t;
}

/* Read one token from the source */
static Token read_token(void)
{
    skip_whitespace();

    if (*src_ptr == '\0')
        return make_token(TK_EOF, "EOF", 0);

    /* Integer literal */
    if (isdigit((unsigned char)*src_ptr)) {
        char buf[64];
        int  i = 0;
        long val = 0;
        int  overflow = 0;
        while (isdigit((unsigned char)*src_ptr)) {
            val = val * 10 + (*src_ptr - '0');
            if (val > INT_MAX) overflow = 1;
            if (i < 63) buf[i++] = *src_ptr;
            src_ptr++;
        }
        buf[i] = '\0';
        if (overflow)
            fprintf(stderr,
                "[Lexer] Warning line %d: integer literal '%s' overflows int, truncated\n",
                line, buf);
        return make_token(TK_INT, buf, (int)val);
    }

    /* Identifier or keyword */
    if (isalpha((unsigned char)*src_ptr) || *src_ptr == '_') {
        char buf[64];
        int  i = 0;
        int  truncated = 0;
        while (isalnum((unsigned char)*src_ptr) || *src_ptr == '_') {
            if (i < 63) buf[i++] = *src_ptr;
            else truncated = 1;
            src_ptr++;
        }
        buf[i] = '\0';
        if (truncated)
            fprintf(stderr,
                "[Lexer] Warning line %d: identifier truncated to 63 characters: '%s'\n",
                line, buf);
        if (strcmp(buf, "print") == 0)
            return make_token(TK_PRINT, buf, 0);
        return make_token(TK_IDENT, buf, 0);
    }

    /* Single-character tokens */
    char ch = *src_ptr++;
    switch (ch) {
        case '+': return make_token(TK_PLUS,      "+", 0);
        case '-': return make_token(TK_MINUS,     "-", 0);
        case '*': return make_token(TK_STAR,      "*", 0);
        case '/': return make_token(TK_SLASH,     "/", 0);
        case '=': return make_token(TK_ASSIGN,    "=", 0);
        case '(': return make_token(TK_LPAREN,    "(", 0);
        case ')': return make_token(TK_RPAREN,    ")", 0);
        case ';': return make_token(TK_SEMICOLON, ";", 0);
        default:
            fprintf(stderr,
                "[Lexer] Error line %d: unknown character '%c' (0x%02x), skipping\n",
                line, isprint((unsigned char)ch) ? ch : '?',
                (unsigned char)ch);
            return read_token();   /* skip and try next */
    }
}

Token lexer_next(void)
{
    if (has_peek) {
        has_peek = 0;
        return peeked;
    }
    return read_token();
}

Token lexer_peek(void)
{
    if (!has_peek) {
        peeked   = read_token();
        has_peek = 1;
    }
    return peeked;
}
