/* codegen.c — Code Generator
 *
 * Emits instructions for a simple stack-based virtual machine (VM).
 *
 * Instruction set:
 *   PUSH  <n>     push integer n onto stack
 *   LOAD  <var>   push current value of variable
 *   STORE <var>   pop top of stack, store in variable
 *   ADD           pop two, push sum
 *   SUB           pop two, push difference (left - right)
 *   MUL           pop two, push product
 *   DIV           pop two, push quotient (left / right)
 *   PRINT         pop top, print it
 *
 * After emitting, the VM is executed immediately so you can see
 * the program run.  The VM is embedded here for self-containedness.
 */

#include "compiler.h"

/* ── instruction definitions ─────────────────────────────── */

typedef enum {
    OP_PUSH, OP_LOAD, OP_STORE,
    OP_ADD, OP_SUB, OP_MUL, OP_DIV,
    OP_PRINT
} Opcode;

typedef struct {
    Opcode opcode;
    int    int_arg;      /* used by PUSH */
    char   str_arg[64];  /* used by LOAD / STORE */
} Instruction;

#define MAX_INSTRUCTIONS 1024
#define STACK_SIZE        256

static Instruction code[MAX_INSTRUCTIONS];
static int         code_len = 0;

static void emit(Opcode op, int iarg, const char *sarg)
{
    if (code_len >= MAX_INSTRUCTIONS) {
        fprintf(stderr, "[CodeGen] Instruction buffer full\n");
        exit(1);
    }
    code[code_len].opcode  = op;
    code[code_len].int_arg = iarg;
    if (sarg)
        strncpy(code[code_len].str_arg, sarg,
                sizeof(code[code_len].str_arg) - 1);
    else
        code[code_len].str_arg[0] = '\0';
    code_len++;
}

/* ── code generation (AST walk) ──────────────────────────── */

static void gen_expr(ASTNode *node)
{
    switch (node->type) {
        case NODE_INT:
            emit(OP_PUSH, node->int_val, NULL);
            break;

        case NODE_IDENT:
            emit(OP_LOAD, 0, node->name);
            break;

        case NODE_BINOP:
            gen_expr(node->left);
            gen_expr(node->right);
            switch (node->op) {
                case '+': emit(OP_ADD, 0, NULL); break;
                case '-': emit(OP_SUB, 0, NULL); break;
                case '*': emit(OP_MUL, 0, NULL); break;
                case '/': emit(OP_DIV, 0, NULL); break;
            }
            break;

        default:
            fprintf(stderr, "[CodeGen] Unexpected expression node\n");
            exit(1);
    }
}

static void gen_stmt(ASTNode *node)
{
    switch (node->type) {
        case NODE_ASSIGN:
            gen_expr(node->child);
            emit(OP_STORE, 0, node->name);
            break;

        case NODE_PRINT:
            gen_expr(node->child);
            emit(OP_PRINT, 0, NULL);
            break;

        default:
            fprintf(stderr, "[CodeGen] Unexpected statement node\n");
            exit(1);
    }
}

/* ── disassembler (for listing) ──────────────────────────── */

static void disassemble(void)
{
    printf("\n── Generated instructions ────────────────────────\n");
    for (int i = 0; i < code_len; i++) {
        printf("  %3d  ", i);
        switch (code[i].opcode) {
            case OP_PUSH:  printf("PUSH  %d",       code[i].int_arg);  break;
            case OP_LOAD:  printf("LOAD  %s",       code[i].str_arg);  break;
            case OP_STORE: printf("STORE %s",       code[i].str_arg);  break;
            case OP_ADD:   printf("ADD");                               break;
            case OP_SUB:   printf("SUB");                               break;
            case OP_MUL:   printf("MUL");                               break;
            case OP_DIV:   printf("DIV");                               break;
            case OP_PRINT: printf("PRINT");                             break;
        }
        printf("\n");
    }
    printf("──────────────────────────────────────────────────\n\n");
}

/* ── stack-based VM ──────────────────────────────────────── */

static void vm_run(SymbolTable *st)
{
    int stack[STACK_SIZE];
    int sp = 0;   /* stack pointer (index of next free slot) */

#define PUSH(v) do { \
    if (sp >= STACK_SIZE) { fprintf(stderr, "[VM] Stack overflow\n"); exit(1); } \
    stack[sp++] = (v); } while(0)

#define POP()  (sp <= 0 ? (fprintf(stderr, "[VM] Stack underflow\n"), exit(1), 0) \
                        : stack[--sp])

    printf("── Program output ────────────────────────────────\n");

    for (int ip = 0; ip < code_len; ip++) {
        Instruction *ins = &code[ip];
        switch (ins->opcode) {
            case OP_PUSH:
                PUSH(ins->int_arg);
                break;

            case OP_LOAD: {
                Symbol *s = NULL;
                for (int i = 0; i < st->count; i++)
                    if (strcmp(st->entries[i].name, ins->str_arg) == 0)
                        { s = &st->entries[i]; break; }
                if (!s) {
                    fprintf(stderr, "[VM] Undefined variable: %s\n",
                            ins->str_arg);
                    exit(1);
                }
                PUSH(s->value);
                break;
            }

            case OP_STORE: {
                int val = POP();
                Symbol *s = NULL;
                for (int i = 0; i < st->count; i++)
                    if (strcmp(st->entries[i].name, ins->str_arg) == 0)
                        { s = &st->entries[i]; break; }
                if (!s) {
                    fprintf(stderr, "[VM] Undefined variable: %s\n",
                            ins->str_arg);
                    exit(1);
                }
                s->value = val;
                break;
            }

            case OP_ADD: { int b = POP(), a = POP(); PUSH(a + b); break; }
            case OP_SUB: { int b = POP(), a = POP(); PUSH(a - b); break; }
            case OP_MUL: { int b = POP(), a = POP(); PUSH(a * b); break; }
            case OP_DIV: {
                int b = POP(), a = POP();
                if (b == 0) {
                    fprintf(stderr, "[VM] Runtime division by zero\n");
                    exit(1);
                }
                PUSH(a / b);
                break;
            }

            case OP_PRINT:
                printf("%d\n", POP());
                break;
        }
    }

    printf("──────────────────────────────────────────────────\n");

#undef PUSH
#undef POP
}

/* ── public entry point ──────────────────────────────────── */

void codegen(ASTNode *root, SymbolTable *st)
{
    code_len = 0;

    for (int i = 0; i < root->stmt_count; i++)
        gen_stmt(root->stmts[i]);

    disassemble();
    vm_run(st);
}
