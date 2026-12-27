#include "compiler.h"

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

static int compile_and_run(struct program_node *program,
                           ds_dynamic_array *variables) {
    char asm_path[] = ".msingi-asm-XXXXXX";
    int asm_fd = mkstemp(asm_path);
    if (asm_fd < 0) {
        perror("mkstemp");
        return 1;
    }

    int saved_stdout = dup(STDOUT_FILENO);
    if (saved_stdout < 0) {
        perror("dup");
        close(asm_fd);
        return 1;
    }

    fflush(stdout);
    dup2(asm_fd, STDOUT_FILENO);
    codegen_program(program, variables);
    fflush(stdout);
    dup2(saved_stdout, STDOUT_FILENO);
    close(saved_stdout);
    close(asm_fd);

    char bin_path[] = ".msingi-bin-XXXXXX";
    int bin_fd = mkstemp(bin_path);
    if (bin_fd < 0) {
        perror("mkstemp");
        unlink(asm_path);
        return 1;
    }
    close(bin_fd);
    unlink(bin_path);

    char command[1024];
    snprintf(command, sizeof command, "fasm %s %s >/dev/null", asm_path,
             bin_path);
    if (system(command) != 0) {
        fprintf(stderr, "ERROR: assembly failed (is fasm installed?)\n");
        unlink(asm_path);
        return 1;
    }

    snprintf(command, sizeof command, "./%s", bin_path);
    int status = system(command);

    unlink(asm_path);
    unlink(bin_path);
    return status == 0 ? 0 : 1;
}

int main(int argc, char **argv) {
    char *source = NULL;
    const char *path = argc > 1 ? argv[1] : NULL;
    int source_length = ds_io_read_file(path, &source);
    if (source_length < 0) {
        return 1;
    }

    ds_dynamic_array tokens;
    ds_dynamic_array_init(&tokens, sizeof(struct token));
    lexer_tokenize(source, (unsigned int)source_length, &tokens);

    struct parser parser;
    parser_init(tokens, &parser);

    struct program_node program;
    parse_program(&parser, &program);

    ds_dynamic_array variables;
    semantic_analyze(&program, &variables);

    if (path == NULL) {
        codegen_program(&program, &variables);
        return 0;
    }

    return compile_and_run(&program, &variables);
}