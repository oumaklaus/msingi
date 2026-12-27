#include "compiler.h"

#include <string.h>

int semantic_find_variable(ds_dynamic_array *variables, const char *ident) {
    for (unsigned int i = 0; i < variables->count; i++) {
        struct variable variable;
        ds_dynamic_array_get(variables, i, &variable);
        if (strcmp(ident, variable.name) == 0) {
            return (int)i;
        }
    }
    return -1;
}

static struct variable *variable_at(ds_dynamic_array *variables, int index) {
    return &((struct variable *)variables->items)[index];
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

static void analyze_term(struct term_node *term, ds_dynamic_array *variables) {
    if (term->kind == TERM_IDENT &&
        semantic_find_variable(variables, term->value) < 0) {
        DS_PANIC("Identifier is not defined %s", term->value);
    }
}

static void analyze_expr(struct expr_node *expr, ds_dynamic_array *variables) {
    if (expr->kind == EXPR_TERM) {
        analyze_term(&expr->term, variables);
        return;
    }

    analyze_term(&expr->add.lhs, variables);
    analyze_term(&expr->add.rhs, variables);
    if (term_type(&expr->add.lhs, variables) !=
        term_type(&expr->add.rhs, variables)) {
        DS_PANIC("Cannot add a string and an integer");
    }
}

static enum value_type expr_type(struct expr_node *expr,
                                 ds_dynamic_array *variables) {
    if (expr->kind == EXPR_TERM) {
        return term_type(&expr->term, variables);
    }
    return term_type(&expr->add.lhs, variables);
}

static void analyze_rel(struct rel_node *rel, ds_dynamic_array *variables) {
    analyze_term(&rel->less_than.lhs, variables);
    analyze_term(&rel->less_than.rhs, variables);
    if (term_type(&rel->less_than.lhs, variables) == VALUE_STRING ||
        term_type(&rel->less_than.rhs, variables) == VALUE_STRING) {
        DS_PANIC("Cannot compare strings with <");
    }
}

static void analyze_instr(struct instr_node *instr,
                          ds_dynamic_array *variables) {
    switch (instr->kind) {
    case INSTR_ASSIGN: {
        analyze_expr(&instr->assign.expr, variables);
        enum value_type type = expr_type(&instr->assign.expr, variables);
        int index = semantic_find_variable(variables, instr->assign.ident);
        if (index < 0) {
            struct variable variable = {
                .name = instr->assign.ident,
                .type = type,
                .str_value = NULL,
            };
            ds_dynamic_array_append(variables, &variable);
        } else if (variable_at(variables, index)->type != type) {
            DS_PANIC("Variable %s cannot change type", instr->assign.ident);
        }
        break;
    }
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
    ds_dynamic_array_init(variables, sizeof(struct variable));
    for (unsigned int i = 0; i < program->instrs.count; i++) {
        struct instr_node instr;
        ds_dynamic_array_get(&program->instrs, i, &instr);
        analyze_instr(&instr, variables);
    }
}