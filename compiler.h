#ifndef COMPILER_H
#define COMPILER_H

#include "ds.h"

/* Tokens produced by the lexer. */
enum token_kind {
    IDENT,
    LABEL,
    INT,
    INPUT,
    OUTPUT,
    GOTO,
    IF,
    THEN,
    EQUAL,
    PLUS,
    LESS_THAN,
    STRING,
    INVALID,
    END
};

struct token {
    enum token_kind kind;
    char *value;
};

/* Abstract syntax tree nodes produced by the parser. */
enum term_kind { TERM_INPUT, TERM_INT, TERM_IDENT, TERM_STRING };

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

/* Variable table entry. Strings are evaluated at compile time. */
enum value_type { VALUE_INT, VALUE_STRING };

struct variable {
    char *name;
    enum value_type type;
    char *str_value;
};

struct parser {
    ds_dynamic_array tokens;
    unsigned int index;
};

/* Compiler stage interfaces. */
int lexer_tokenize(char *buffer, unsigned int length, ds_dynamic_array *tokens);
void parser_init(ds_dynamic_array tokens, struct parser *parser);
void parse_program(struct parser *parser, struct program_node *program);
int semantic_find_variable(ds_dynamic_array *variables, const char *ident);
void semantic_analyze(struct program_node *program, ds_dynamic_array *variables);
void codegen_program(struct program_node *program, ds_dynamic_array *variables);

#endif
