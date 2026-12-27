#include "compiler.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_STRING_LITERALS 256

static char *string_literals[MAX_STRING_LITERALS];
static int string_literal_count;

static struct variable *variable_at(ds_dynamic_array *variables, int index) {
    return &((struct variable *)variables->items)[index];
}

static char *dup_string(const char *value) {
    size_t len = strlen(value);
    char *copy = malloc(len + 1);
    if (copy == NULL) {
        DS_PANIC("Out of memory");
    }
    memcpy(copy, value, len + 1);
    return copy;
}

static int add_string_literal(const char *value) {
    if (string_literal_count >= MAX_STRING_LITERALS) {
        DS_PANIC("Too many string literals");
    }
    int id = string_literal_count++;
    string_literals[id] = dup_string(value);
    return id;
}

static char *concat_strings(const char *lhs, const char *rhs) {
    size_t lhs_len = strlen(lhs);
    size_t rhs_len = strlen(rhs);
    char *joined = malloc(lhs_len + rhs_len + 1);
    if (joined == NULL) {
        DS_PANIC("Out of memory");
    }
    memcpy(joined, lhs, lhs_len);
    memcpy(joined + lhs_len, rhs, rhs_len + 1);
    return joined;
}

static enum value_type term_type(struct term_node *term,
                                 ds_dynamic_array *variables) {
    if (term->kind == TERM_STRING) {
        return VALUE_STRING;
    }
    if (term->kind == TERM_IDENT) {
        int index = semantic_find_variable(variables, term->value);
        if (index >= 0) {
            return variable_at(variables, index)->type;
        }
    }
    return VALUE_INT;
}

static enum value_type expr_type(struct expr_node *expr,
                                 ds_dynamic_array *variables) {
    if (expr->kind == EXPR_TERM) {
        return term_type(&expr->term, variables);
    }
    return term_type(&expr->add.lhs, variables);
}

static char *term_to_string(struct term_node *term,
                            ds_dynamic_array *variables) {
    if (term->kind == TERM_STRING) {
        return dup_string(term->value);
    }
    if (term->kind == TERM_IDENT) {
        int index = semantic_find_variable(variables, term->value);
        if (index < 0 || variable_at(variables, index)->str_value == NULL) {
            DS_PANIC("String variable has no value: %s", term->value);
        }
        return dup_string(variable_at(variables, index)->str_value);
    }
    DS_PANIC("Expected a string value");
    return NULL;
}

static char *expr_to_string(struct expr_node *expr,
                            ds_dynamic_array *variables) {
    if (expr->kind == EXPR_TERM) {
        return term_to_string(&expr->term, variables);
    }

    char *lhs = term_to_string(&expr->add.lhs, variables);
    char *rhs = term_to_string(&expr->add.rhs, variables);
    char *joined = concat_strings(lhs, rhs);
    free(lhs);
    free(rhs);
    return joined;
}

static void generate_term(struct term_node *term, ds_dynamic_array *variables) {
    switch (term->kind) {
    case TERM_INPUT:
        printf("    read 0, line, LINE_MAX\n");
        printf("    mov rdi, line\n");
        printf("    call strlen\n");
        printf("    mov rdi, line\n");
        printf("    mov rsi, rax\n");
        printf("    call parse_uint\n");
        break;
    case TERM_INT:
        printf("    mov rax, %s\n", term->value);
        break;
    case TERM_STRING: {
        int id = add_string_literal(term->value);
        printf("    mov rax, str%d\n", id);
        break;
    }
    case TERM_IDENT: {
        int index = semantic_find_variable(variables, term->value);
        if (index < 0) {
            DS_PANIC("Identifier is not defined %s", term->value);
        }
        if (variable_at(variables, index)->type == VALUE_STRING) {
            int id = add_string_literal(variable_at(variables, index)->str_value);
            printf("    mov rax, str%d\n", id);
        } else {
            printf("    mov rax, qword [rbp - %d]\n", index * 8 + 8);
        }
        break;
    }
    }
}

static void generate_expr(struct expr_node *expr, ds_dynamic_array *variables) {
    if (expr->kind == EXPR_TERM) {
        generate_term(&expr->term, variables);
        return;
    }

    generate_term(&expr->add.lhs, variables);
    printf("    mov rdx, rax\n");
    generate_term(&expr->add.rhs, variables);
    printf("    add rax, rdx\n");
}

static void generate_rel(struct rel_node *rel, ds_dynamic_array *variables) {
    generate_term(&rel->less_than.lhs, variables);
    printf("    mov rdx, rax\n");
    generate_term(&rel->less_than.rhs, variables);
    printf("    cmp rdx, rax\n");
    printf("    setl al\n");
    printf("    and al, 1\n");
    printf("    movzx rax, al\n");
}

static void generate_instr(struct instr_node *instr, ds_dynamic_array *variables,
                           int *if_count) {
    switch (instr->kind) {
    case INSTR_ASSIGN: {
        int index = semantic_find_variable(variables, instr->assign.ident);
        if (expr_type(&instr->assign.expr, variables) == VALUE_STRING) {
            variable_at(variables, index)->str_value =
                expr_to_string(&instr->assign.expr, variables);
            break;
        }
        generate_expr(&instr->assign.expr, variables);
        printf("    mov qword [rbp - %d], rax\n", index * 8 + 8);
        break;
    }
    case INSTR_IF: {
        generate_rel(&instr->if_.rel, variables);
        int label = (*if_count)++;
        printf("    test rax, rax\n");
        printf("    jz .endif%d\n", label);
        generate_instr(instr->if_.instr, variables, if_count);
        printf(".endif%d:\n", label);
        break;
    }
    case INSTR_GOTO:
        printf("    jmp .%s\n", instr->goto_.label);
        break;
    case INSTR_OUTPUT:
        if (term_type(&instr->output.term, variables) == VALUE_STRING) {
            generate_term(&instr->output.term, variables);
            printf("    mov rdi, 1\n");
            printf("    mov rsi, rax\n");
            printf("    call write_cstr\n");
            printf("    mov rdi, 1\n");
            printf("    mov rsi, nl\n");
            printf("    call write_cstr\n");
            break;
        }
        generate_term(&instr->output.term, variables);
        printf("    mov rdi, 1\n");
        printf("    mov rsi, rax\n");
        printf("    call write_uint\n");
        break;
    case INSTR_LABEL:
        printf(".%s:\n", instr->label.label);
        break;
    }
}

void codegen_program(struct program_node *program, ds_dynamic_array *variables) {
    int if_count = 0;
    string_literal_count = 0;

    printf("format ELF64 executable\n");
    printf("LINE_MAX equ 1024\n");
    printf("segment readable executable\n");
    printf("include \"linux.inc\"\n");
    printf("include \"utils.inc\"\n");
    printf("entry _start\n");
    printf("_start:\n");
    printf("    mov rbp, rsp\n");
    printf("    sub rsp, %d\n", variables->count * 8);

    for (unsigned int i = 0; i < program->instrs.count; i++) {
        struct instr_node instr;
        ds_dynamic_array_get(&program->instrs, i, &instr);
        generate_instr(&instr, variables, &if_count);
    }

    printf("    add rsp, %d\n", variables->count * 8);
    printf("    mov rax, 60\n");
    printf("    xor rdi, rdi\n");
    printf("    syscall\n");
    printf("segment readable writeable\n");
    printf("line rb LINE_MAX\n");
    for (int i = 0; i < string_literal_count; i++) {
        size_t len = strlen(string_literals[i]);
        printf("str%d db ", i);
        for (size_t j = 0; j < len; j++) {
            printf("%d,", (unsigned char)string_literals[i][j]);
        }
        printf("0\n");
    }
    if (string_literal_count > 0) {
        printf("nl db 10, 0\n");
    }
}