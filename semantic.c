#include "compiler.h"

#include <string.h>

int semantic_find_variable(ds_dynamic_array *variables, const char *ident) {
    for (unsigned int i = 0; i < variables->count; i++) {
        char *variable = NULL;
        ds_dynamic_array_get(variables, i, &variable);
        if (strcmp(ident, variable) == 0) {
            return (int)i;
        }
    }
    return -1;
}

static void analyze_term(struct term_node *term, ds_dynamic_array *variables) {
    if (term->kind == TERM_IDENT &&
        semantic_find_variable(variables, term->value) < 0) {
        DS_PANIC("Identifier is not defined %s", term->value);
    }
}

static void analyze_expr(struct expr_node *expr, ds_dynamic_array *variables) {
    if (expr->kind == EXPR_TERM) {
        analyze_term(&expr->term, variables);
    } else {
        analyze_term(&expr->add.lhs, variables);
        analyze_term(&expr->add.rhs, variables);
    }
}

static void analyze_rel(struct rel_node *rel, ds_dynamic_array *variables) {
    analyze_term(&rel->less_than.lhs, variables);
    analyze_term(&rel->less_than.rhs, variables);
}

static void analyze_instr(struct instr_node *instr, ds_dynamic_array *variables) {
    switch (instr->kind) {
    case INSTR_ASSIGN:
        analyze_expr(&instr->assign.expr, variables);
        if (semantic_find_variable(variables, instr->assign.ident) < 0) {
            ds_dynamic_array_append(variables, &instr->assign.ident);
        }
        break;
    case INSTR_IF:
        analyze_rel(&instr->if_.rel, variables);
        analyze_instr(instr->if_.instr, variables);
        break;
    case INSTR_OUTPUT:
        analyze_term(&instr->output.term, variables);
        break;
    case INSTR_GOTO:
    case INSTR_LABEL:
        break;
    }
}

void semantic_analyze(struct program_node *program, ds_dynamic_array *variables) {
    ds_dynamic_array_init(variables, sizeof(char *));
    for (unsigned int i = 0; i < program->instrs.count; i++) {
        struct instr_node instr;
        ds_dynamic_array_get(&program->instrs, i, &instr);
        analyze_instr(&instr, variables);
    }
}
