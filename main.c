/* main.c — Mini Compiler Driver
 *
 * Usage:
 *   ./compiler <source_file>      compile and run a file
 *   ./compiler                    run built-in demo program
 *
 * Pipeline:
 *   source → Lexer → Parser → Semantic → CodeGen → VM
 */

#include "compiler.h"

/* ── demo source program ──────────────────────────────────── */

static const char *demo_src =
    "// Mini compiler demo\n"
    "x = 5 + 3 * 2;\n"       /* x = 11 (precedence: * before +) */
    "y = x - 4;\n"            /* y = 7  */
    "z = (x + y) * 2;\n"      /* z = 36 */
    "result = z / 4;\n"        /* result = 9 */
    "print result;\n"
    "print x + y + z;\n";     /* 11 + 7 + 36 = 54 */

/* ── helpers ──────────────────────────────────────────────── */

static char *read_file(const char *path)
{
    FILE *f = fopen(path, "r");
    if (!f) { perror(path); exit(1); }
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    rewind(f);
    char *buf = malloc(sz + 1);
    if (!buf) { perror("malloc"); exit(1); }
    fread(buf, 1, sz, f);
    buf[sz] = '\0';
    fclose(f);
    return buf;
}

/* ── main ─────────────────────────────────────────────────── */

int main(int argc, char *argv[])
{
    const char *src;
    char       *file_buf = NULL;

    if (argc >= 2) {
        file_buf = read_file(argv[1]);
        src = file_buf;
        printf("Compiling: %s\n\n", argv[1]);
    } else {
        src = demo_src;
        printf("No file given — running built-in demo.\n\n");
        printf("Source:\n%s\n", demo_src);
    }

    /* ── Phase 1: Lexical analysis ──────────────────────── */
    printf("── Phase 1: Lexer ────────────────────────────────\n");
    lexer_init(src);

    /* Print token stream */
    {
        const char *type_names[] = {
            "INT","IDENT","PLUS","MINUS","STAR","SLASH",
            "ASSIGN","LPAREN","RPAREN","PRINT","SEMICOLON","EOF"
        };
        /* Re-init to scan tokens for display */
        lexer_init(src);
        Token t;
        while ((t = lexer_next()).type != TK_EOF) {
            printf("  %-12s '%s'", type_names[t.type], t.lexeme);
            if (t.type == TK_INT) printf("  val=%d", t.int_val);
            printf("\n");
        }
    }
    printf("──────────────────────────────────────────────────\n\n");

    /* ── Phase 2: Parsing ───────────────────────────────── */
    printf("── Phase 2: Parser (AST) ─────────────────────────\n");
    lexer_init(src);          /* rewind for real parse */
    ASTNode *ast = parse();
    ast_print(ast, 0);
    printf("──────────────────────────────────────────────────\n\n");

    /* ── Phase 3: Semantic analysis ─────────────────────── */
    printf("── Phase 3: Semantic analysis ────────────────────\n");
    SymbolTable st;
    symtab_init(&st);
    int sem_ok = semantic_check(ast, &st);
    if (sem_ok != 0) {
        fprintf(stderr, "Compilation aborted due to semantic errors.\n");
        ast_free(ast);
        free(file_buf);
        return 1;
    }
    printf("  Symbols:");
    for (int i = 0; i < st.count; i++)
        printf("  %s", st.entries[i].name);
    printf("\n──────────────────────────────────────────────────\n\n");

    /* ── Phase 4: Code generation + VM execution ─────────── */
    printf("── Phase 4: Code generation & execution ──────────\n");
    codegen(ast, &st);

    ast_free(ast);
    free(file_buf);
    return 0;
}
