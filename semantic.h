#ifndef SEMANTIC_H
#define SEMANTIC_H

#include "ast.h"
#include "ds.h"

int semantic_find_variable(ds_dynamic_array *variables, const char *ident);
void semantic_analyze(struct program_node *program, ds_dynamic_array *variables);

#endif
