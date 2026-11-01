#ifndef CODEGEN_H
#define CODEGEN_H

#include "ast.h"
#include "ds.h"

void codegen_program(struct program_node *program, ds_dynamic_array *variables);

#endif
