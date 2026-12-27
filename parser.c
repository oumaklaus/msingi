#include "compiler.h"

#include <stdlib.h>

static const char *show_token_kind(enum token_kind kind) {
    switch (kind) {
    case IDENT: return "ident";
    case LABEL: return "label";
    case INT: return "int";
    case INPUT: return "input";
    case OUTPUT: return "output";
    case GOTO: return "goto";
    case IF: return "if";
    case THEN: return "then";
    case EQUAL: return "equal";
    case PLUS: return "plus";
    case LESS_THAN: return "less_than";
    case STRING: return "string";
    case INVALID: return "invalid";
    case END: return "end";
    }
    return "unknown";
}

static void parser_current(struct parser *parser, struct token *token) {
    ds_dynamic_array_get(&parser->tokens, parser->index, token);
}

static void parser_advance(struct parser *parser) { parser->index++; }

void parser_init(ds_dynamic_array tokens, struct parser *parser) {
    parser->tokens = tokens;
    parser->index = 0;
}

static void parse_term(struct parser *parser, struct term_node *term) {
    struct token token;
    parser_current(parser, &token);

    if (token.kind == INPUT) {
        term->kind = TERM_INPUT;
        term->value = NULL;
    } else if (token.kind == INT) {
        term->kind = TERM_INT;
        term->value = token.value;
    } else if (token.kind == IDENT) {
        term->kind = TERM_IDENT;
        term->value = token.value;
    } else if (token.kind == STRING) {
        term->kind = TERM_STRING;
        term->value = token.value;
    } else {
        DS_PANIC("Expected a term (input, int or ident) but found %s",
                 show_token_kind(token.kind));
    }

    parser_advance(parser);
}

static void parse_expr(struct parser *parser, struct expr_node *expr) {
    struct token token;
    struct term_node lhs;
    struct term_node rhs;

    parse_term(parser, &lhs);
    parser_current(parser, &token);
    if (token.kind == PLUS) {
        parser_advance(parser);
        parse_term(parser, &rhs);
        expr->kind = EXPR_PLUS;
        expr->add.lhs = lhs;
        expr->add.rhs = rhs;
    } else {
        expr->kind = EXPR_TERM;
        expr->term = lhs;
    }
}

static void parse_rel(struct parser *parser, struct rel_node *rel) {
    struct token token;
    struct term_node lhs;
    struct term_node rhs;

    parse_term(parser, &lhs);
    parser_current(parser, &token);
    if (token.kind != LESS_THAN) {
        DS_PANIC("Expected rel (<) found %s", show_token_kind(token.kind));
    }

    parser_advance(parser);
    parse_term(parser, &rhs);
    rel->kind = REL_LESS_THAN;
    rel->less_than.lhs = lhs;
    rel->less_than.rhs = rhs;
}

static void parse_instr(struct parser *parser, struct instr_node *instr);

static void parse_assign(struct parser *parser, struct instr_node *instr) {
    struct token token;
    instr->kind = INSTR_ASSIGN;

    parser_current(parser, &token);
    instr->assign.ident = token.value;
    parser_advance(parser);

    parser_current(parser, &token);
    if (token.kind != EQUAL) {
        DS_PANIC("Expected equal found %s", show_token_kind(token.kind));
    }
    parser_advance(parser);
    parse_expr(parser, &instr->assign.expr);
}

static void parse_if(struct parser *parser, struct instr_node *instr) {
    struct token token;
    instr->kind = INSTR_IF;
    parser_advance(parser);
    parse_rel(parser, &instr->if_.rel);

    parser_current(parser, &token);
    if (token.kind != THEN) {
        DS_PANIC("Expected then found %s", show_token_kind(token.kind));
    }
    parser_advance(parser);

    instr->if_.instr = malloc(sizeof(struct instr_node));
    if (instr->if_.instr == NULL) {
        DS_PANIC("Failed to allocate if instruction");
    }
    parse_instr(parser, instr->if_.instr);
}

static void parse_goto(struct parser *parser, struct instr_node *instr) {
    struct token token;
    instr->kind = INSTR_GOTO;
    parser_advance(parser);

    parser_current(parser, &token);
    if (token.kind != LABEL) {
        DS_PANIC("Expected label found %s", show_token_kind(token.kind));
    }
    instr->goto_.label = token.value;
    parser_advance(parser);
}

static void parse_output(struct parser *parser, struct instr_node *instr) {
    instr->kind = INSTR_OUTPUT;
    parser_advance(parser);
    parse_term(parser, &instr->output.term);
}

static void parse_label(struct parser *parser, struct instr_node *instr) {
    struct token token;
    instr->kind = INSTR_LABEL;
    parser_current(parser, &token);
    instr->label.label = token.value;
    parser_advance(parser);
}

static void parse_instr(struct parser *parser, struct instr_node *instr) {
    struct token token;
    parser_current(parser, &token);

    if (token.kind == IDENT) {
        parse_assign(parser, instr);
    } else if (token.kind == IF) {
        parse_if(parser, instr);
    } else if (token.kind == GOTO) {
        parse_goto(parser, instr);
    } else if (token.kind == OUTPUT) {
        parse_output(parser, instr);
    } else if (token.kind == LABEL) {
        parse_label(parser, instr);
    } else {
        DS_PANIC("unexpected token %s", show_token_kind(token.kind));
    }
}

void parse_program(struct parser *parser, struct program_node *program) {
    ds_dynamic_array_init(&program->instrs, sizeof(struct instr_node));

    struct token token;
    do {
        struct instr_node instr;
        parse_instr(parser, &instr);
        ds_dynamic_array_append(&program->instrs, &instr);
        parser_current(parser, &token);
    } while (token.kind != END);
}
