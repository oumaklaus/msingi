#ifndef AST_H
#define AST_H

#include "ds.h"

enum term_kind { TERM_INPUT, TERM_INT, TERM_IDENT };

struct term_node {
    enum term_kind kind;
    char *value;
};

enum expr_kind { EXPR_TERM, EXPR_PLUS };

struct term_binary_node {
    struct term_node lhs;
    struct term_node rhs;
};

struct expr_node {
    enum expr_kind kind;
    union {
        struct term_node term;
        struct term_binary_node add;
    };
};

enum rel_kind { REL_LESS_THAN };

struct rel_node {
    enum rel_kind kind;
    struct term_binary_node less_than;
};

enum instr_kind {
    INSTR_ASSIGN,
    INSTR_IF,
    INSTR_GOTO,
    INSTR_OUTPUT,
    INSTR_LABEL
};

struct instr_node;

struct assign_node {
    char *ident;
    struct expr_node expr;
};

struct if_node {
    struct rel_node rel;
    struct instr_node *instr;
};

struct goto_node {
    char *label;
};

struct output_node {
    struct term_node term;
};

struct label_node {
    char *label;
};

struct instr_node {
    enum instr_kind kind;
    union {
        struct assign_node assign;
        struct if_node if_;
        struct goto_node goto_;
        struct output_node output;
        struct label_node label;
    };
};

struct program_node {
    ds_dynamic_array instrs;
};

#endif
