#ifndef COMPILER_H
#define COMPILER_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* ─── Token types ─────────────────────────────────────────── */
typedef enum {
    TK_INT,        /* integer literal */
    TK_IDENT,      /* identifier      */
    TK_PLUS,
    TK_MINUS,
    TK_STAR,
    TK_SLASH,
    TK_ASSIGN,     /* =               */
    TK_LPAREN,
    TK_RPAREN,
    TK_PRINT,      /* print keyword   */
    TK_SEMICOLON,
    TK_EOF
} TokenType;

typedef struct {
    TokenType type;
    char      lexeme[64];
    int       int_val;   /* filled for TK_INT */
    int       line;      /* source line number */
} Token;

/* ─── AST node types ──────────────────────────────────────── */
typedef enum {
    NODE_INT,
    NODE_IDENT,
    NODE_BINOP,
    NODE_ASSIGN,
    NODE_PRINT,
    NODE_PROGRAM   /* list of statements */
} NodeType;

typedef struct ASTNode {
    NodeType       type;
    /* NODE_INT */
    int            int_val;
    /* NODE_IDENT / NODE_ASSIGN lhs */
    char           name[64];
    /* NODE_BINOP */
    char           op;
    struct ASTNode *left;
    struct ASTNode *right;
    /* NODE_PRINT / expr child */
    struct ASTNode *child;
    /* NODE_PROGRAM: array of statement nodes */
    struct ASTNode **stmts;
    int             stmt_count;
} ASTNode;

/* ─── Symbol table entry ──────────────────────────────────── */
typedef struct {
    char name[64];
    int  value;
    int  defined;
    int  is_const;    /* 1 if value is known at compile time */
    int  const_val;   /* the compile-time value, if is_const */
} Symbol;

#define MAX_SYMBOLS 256

typedef struct {
    Symbol entries[MAX_SYMBOLS];
    int    count;
} SymbolTable;

/* ─── Function prototypes ─────────────────────────────────── */

/* lexer.c */
void  lexer_init(const char *src);
Token lexer_next(void);
Token lexer_peek(void);
int   lexer_line(void);   /* current source line number */

/* parser.c */
ASTNode *parse(void);
void     ast_free(ASTNode *node);
void     ast_print(ASTNode *node, int indent);

/* semantic.c */
int  semantic_check(ASTNode *root, SymbolTable *st);
void symtab_init(SymbolTable *st);

/* codegen.c */
void codegen(ASTNode *root, SymbolTable *st);

#endif /* COMPILER_H */
