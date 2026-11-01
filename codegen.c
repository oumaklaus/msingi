#include "codegen.h"

#include "semantic.h"

#include <stdio.h>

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
    case TERM_IDENT: {
        int index = semantic_find_variable(variables, term->value);
        printf("    mov rax, qword [rbp - %d]\n", index * 8 + 8);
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
        generate_expr(&instr->assign.expr, variables);
        int index = semantic_find_variable(variables, instr->assign.ident);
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
}
