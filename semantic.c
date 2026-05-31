/* semantic.c — Semantic Analyzer
 *
 * Walks the AST and enforces semantic rules:
 *   1. Variables must be assigned before use.
 *   2. Division by zero — catches both literal (10 / 0) and
 *      constant-foldable cases (10 / (5 - 5)).
 *   3. Warns when a variable is reassigned (shadows previous value).
 *   4. Populates the SymbolTable with every assigned variable.
 *
 * Returns 0 on success, non-zero if any semantic error is found.
 * All errors are printed to stderr; analysis continues after errors
 * to report as many problems as possible in one pass.
 */

#include "compiler.h"

/* ── symbol table helpers ────────────────────────────────── */

void symtab_init(SymbolTable *st)
{
    st->count = 0;
}

static Symbol *symtab_lookup(SymbolTable *st, const char *name)
{
    for (int i = 0; i < st->count; i++)
        if (strcmp(st->entries[i].name, name) == 0)
            return &st->entries[i];
    return NULL;
}

static Symbol *symtab_define(SymbolTable *st, const char *name, int reassign_warn)
{
    Symbol *s = symtab_lookup(st, name);
    if (s) {
        if (reassign_warn && s->defined)
            fprintf(stderr,
                "[Semantic] Warning: variable '%s' is being reassigned\n", name);
        s->defined = 1;
        return s;
    }
    if (st->count >= MAX_SYMBOLS) {
        fprintf(stderr, "[Semantic] Error: symbol table overflow (max %d variables)\n",
                MAX_SYMBOLS);
        exit(1);
    }
    s = &st->entries[st->count++];
    strncpy(s->name, name, sizeof(s->name) - 1);
    s->defined   = 1;
    s->value     = 0;
    s->is_const  = 0;
    return s;
}

/* ── constant folding helper ─────────────────────────────────
 * Tries to evaluate a node to a compile-time constant.
 * Returns 1 and sets *out if the node is constant, else 0.
 * Used only for div-by-zero detection — not a full optimizer.
 */
static int try_const_eval(ASTNode *node, SymbolTable *st, int *out)
{
    if (!node) return 0;

    if (node->type == NODE_INT) {
        *out = node->int_val;
        return 1;
    }

    if (node->type == NODE_IDENT) {
        Symbol *s = symtab_lookup(st, node->name);
        if (s && s->is_const) {
            *out = s->const_val;
            return 1;
        }
        return 0;
    }

    if (node->type == NODE_BINOP) {
        int lv, rv;
        if (!try_const_eval(node->left,  st, &lv)) return 0;
        if (!try_const_eval(node->right, st, &rv)) return 0;
        switch (node->op) {
            case '+': *out = lv + rv; return 1;
            case '-': *out = lv - rv; return 1;
            case '*': *out = lv * rv; return 1;
            case '/':
                if (rv == 0) return 0;   /* let caller handle */
                *out = lv / rv; return 1;
        }
    }
    return 0;
}

/* ── recursive AST walker ────────────────────────────────── */

static int check_expr(ASTNode *node, SymbolTable *st)
{
    if (!node) return 0;
    int errors = 0;

    switch (node->type) {
        case NODE_INT:
            break;

        case NODE_IDENT: {
            Symbol *s = symtab_lookup(st, node->name);
            if (!s || !s->defined) {
                fprintf(stderr,
                    "[Semantic] Error: variable '%s' used before assignment\n",
                    node->name);
                errors++;
            }
            break;
        }

        case NODE_BINOP:
            errors += check_expr(node->left,  st);
            errors += check_expr(node->right, st);

            if (node->op == '/') {
                /* Case 1: literal zero  →  x / 0 */
                if (node->right->type == NODE_INT &&
                    node->right->int_val == 0) {
                    fprintf(stderr,
                        "[Semantic] Error: division by zero (literal divisor is 0)\n");
                    errors++;
                }
                /* Case 2: constant-foldable zero  →  x / (a - a) */
                else {
                    int val;
                    if (try_const_eval(node->right, st, &val) && val == 0) {
                        fprintf(stderr,
                            "[Semantic] Error: division by zero "
                            "(divisor evaluates to 0 at compile time)\n");
                        errors++;
                    }
                }
            }
            break;

        default:
            fprintf(stderr,
                "[Semantic] Error: unexpected node type %d in expression\n",
                node->type);
            errors++;
            break;
    }
    return errors;
}

static int check_stmt(ASTNode *node, SymbolTable *st)
{
    if (!node) return 0;
    int errors = 0;

    switch (node->type) {
        case NODE_ASSIGN: {
            /* Check RHS first, then define/update the variable */
            errors += check_expr(node->child, st);
            Symbol *s = symtab_define(st, node->name, 1 /* warn on reassign */);

            /* Track compile-time constant values for folding */
            int val;
            if (try_const_eval(node->child, st, &val)) {
                s->is_const  = 1;
                s->const_val = val;
            } else {
                s->is_const = 0;
            }
            break;
        }

        case NODE_PRINT:
            errors += check_expr(node->child, st);
            break;

        default:
            fprintf(stderr,
                "[Semantic] Error: unknown statement node type %d\n",
                node->type);
            errors++;
            break;
    }
    return errors;
}

/* ── public entry point ──────────────────────────────────── */

int semantic_check(ASTNode *root, SymbolTable *st)
{
    if (!root || root->type != NODE_PROGRAM) {
        fprintf(stderr, "[Semantic] Error: invalid AST root\n");
        return 1;
    }

    int errors = 0;
    for (int i = 0; i < root->stmt_count; i++)
        errors += check_stmt(root->stmts[i], st);

    if (errors == 0)
        printf("[Semantic] OK — %d symbol(s) defined\n", st->count);
    else
        fprintf(stderr, "[Semantic] %d error(s) found — compilation aborted\n",
                errors);

    return errors > 0 ? 1 : 0;
}
