/* parser.c — Syntactic Analyzer (Recursive Descent)
 *
 * Grammar (EBNF):
 *   program  → stmt* EOF
 *   stmt     → assign_stmt | print_stmt
 *   assign   → IDENT '=' expr ';'
 *   print    → 'print' expr ';'
 *   expr     → term  (( '+' | '-' ) term)*
 *   term     → factor (( '*' | '/' ) factor)*
 *   factor   → INT | IDENT | '(' expr ')'
 *
 * Operator precedence handled naturally by the grammar layers:
 *   expr < term < factor  (higher layer = higher precedence)
 */

#include "compiler.h"

/* ── helpers ─────────────────────────────────────────────── */

static ASTNode *new_node(NodeType type)
{
    ASTNode *n = calloc(1, sizeof(ASTNode));
    if (!n) { perror("calloc"); exit(1); }
    n->type = type;
    return n;
}

static Token current;   /* most recently consumed token */

static Token advance(void)
{
    current = lexer_next();
    return current;
}

static Token peek(void)
{
    return lexer_peek();
}

static Token expect(TokenType type, const char *what)
{
    Token t = advance();
    if (t.type != type) {
        fprintf(stderr,
            "[Parser] Error line %d: expected %s, got '%s'\n",
            t.line, what, t.lexeme);
        exit(1);
    }
    return t;
}

/* ── grammar rules ───────────────────────────────────────── */

static ASTNode *parse_expr(void);   /* forward declaration */

static ASTNode *parse_factor(void)
{
    Token t = advance();

    if (t.type == TK_INT) {
        ASTNode *n = new_node(NODE_INT);
        n->int_val = t.int_val;
        return n;
    }

    if (t.type == TK_IDENT) {
        ASTNode *n = new_node(NODE_IDENT);
        strncpy(n->name, t.lexeme, sizeof(n->name) - 1);
        return n;
    }

    if (t.type == TK_LPAREN) {
        ASTNode *n = parse_expr();
        expect(TK_RPAREN, "')'");
        return n;
    }

    fprintf(stderr,
        "[Parser] Error line %d: unexpected token in expression: '%s'\n",
        t.line, t.lexeme);
    exit(1);
}

static ASTNode *parse_term(void)
{
    ASTNode *left = parse_factor();

    while (peek().type == TK_STAR || peek().type == TK_SLASH) {
        Token op  = advance();
        ASTNode *right = parse_factor();
        ASTNode *node  = new_node(NODE_BINOP);
        node->op    = op.lexeme[0];
        node->left  = left;
        node->right = right;
        left = node;
    }
    return left;
}

static ASTNode *parse_expr(void)
{
    ASTNode *left = parse_term();

    while (peek().type == TK_PLUS || peek().type == TK_MINUS) {
        Token op  = advance();
        ASTNode *right = parse_term();
        ASTNode *node  = new_node(NODE_BINOP);
        node->op    = op.lexeme[0];
        node->left  = left;
        node->right = right;
        left = node;
    }
    return left;
}

static ASTNode *parse_stmt(void)
{
    Token t = peek();

    /* print statement */
    if (t.type == TK_PRINT) {
        advance();   /* consume 'print' */
        ASTNode *expr = parse_expr();
        expect(TK_SEMICOLON, "';'");
        ASTNode *n = new_node(NODE_PRINT);
        n->child = expr;
        return n;
    }

    /* assignment: IDENT '=' expr ';' */
    if (t.type == TK_IDENT) {
        Token id = advance();
        expect(TK_ASSIGN, "'='");
        ASTNode *expr = parse_expr();
        expect(TK_SEMICOLON, "';'");
        ASTNode *n = new_node(NODE_ASSIGN);
        strncpy(n->name, id.lexeme, sizeof(n->name) - 1);
        n->child = expr;
        return n;
    }

    fprintf(stderr,
        "[Parser] Error line %d: expected statement, got '%s'\n",
        t.line, t.lexeme);
    exit(1);
}

/* ── public entry point ──────────────────────────────────── */

ASTNode *parse(void)
{
    ASTNode *root = new_node(NODE_PROGRAM);
    root->stmts   = malloc(sizeof(ASTNode *) * 256);
    if (!root->stmts) { perror("malloc"); exit(1); }

    while (peek().type != TK_EOF) {
        root->stmts[root->stmt_count++] = parse_stmt();
        if (root->stmt_count >= 256) {
            fprintf(stderr, "[Parser] Too many statements\n");
            exit(1);
        }
    }
    return root;
}

/* ── AST utilities ───────────────────────────────────────── */


void ast_print(ASTNode *node, int indent)
{
    if (!node) return;
    for (int i = 0; i < indent; i++) printf("  ");

    switch (node->type) {
        case NODE_INT:
            printf("INT(%d)\n", node->int_val);
            break;
        case NODE_IDENT:
            printf("IDENT(%s)\n", node->name);
            break;
        case NODE_BINOP:
            printf("BINOP('%c')\n", node->op);
            ast_print(node->left,  indent + 1);
            ast_print(node->right, indent + 1);
            break;
        case NODE_ASSIGN:
            printf("ASSIGN(%s)\n", node->name);
            ast_print(node->child, indent + 1);
            break;
        case NODE_PRINT:
            printf("PRINT\n");
            ast_print(node->child, indent + 1);
            break;
        case NODE_PROGRAM:
            printf("PROGRAM (%d stmts)\n", node->stmt_count);
            for (int i = 0; i < node->stmt_count; i++)
                ast_print(node->stmts[i], indent + 1);
            break;
    }
}

void ast_free(ASTNode *node)
{
    if (!node) return;
    ast_free(node->left);
    ast_free(node->right);
    ast_free(node->child);
    if (node->type == NODE_PROGRAM) {
        for (int i = 0; i < node->stmt_count; i++)
            ast_free(node->stmts[i]);
        free(node->stmts);
    }
    free(node);
}
