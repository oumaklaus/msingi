#ifndef LEXER_H
#define LEXER_H

#include "ds.h"

int lexer_tokenize(char *buffer, unsigned int length, ds_dynamic_array *tokens);

#endif
