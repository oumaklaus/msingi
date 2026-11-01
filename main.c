#include "ds.h"

#include "ast.h"
#include "codegen.h"
#include "lexer.h"
#include "parser.h"
#include "semantic.h"
#include "token.h"

int main(void) {
    char *source = NULL;
    int source_length = ds_io_read_file(NULL, &source);

    ds_dynamic_array tokens;
    ds_dynamic_array_init(&tokens, sizeof(struct token));
    lexer_tokenize(source, (unsigned int)source_length, &tokens);

    struct parser parser;
    parser_init(tokens, &parser);

    struct program_node program;
    parse_program(&parser, &program);

    ds_dynamic_array variables;
    semantic_analyze(&program, &variables);
    codegen_program(&program, &variables);

    return 0;
}
