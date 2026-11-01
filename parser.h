#ifndef PARSER_H
#define PARSER_H

#include "ast.h"
#include "ds.h"

struct parser {
    ds_dynamic_array tokens;
    unsigned int index;
};

void parser_init(ds_dynamic_array tokens, struct parser *parser);
void parse_program(struct parser *parser, struct program_node *program);

#endif
