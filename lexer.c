#include "compiler.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

struct lexer {
    char *buffer;
    unsigned int buffer_len;
    unsigned int pos;
    unsigned int read_pos;
    char ch;
};

static char lexer_peek_char(struct lexer *lexer) {
    if (lexer->read_pos >= lexer->buffer_len) {
        return EOF;
    }

    return lexer->buffer[lexer->read_pos];
}

static char lexer_read_char(struct lexer *lexer) {
    lexer->ch = lexer_peek_char(lexer);
    lexer->pos = lexer->read_pos;
    lexer->read_pos += 1;
    return lexer->ch;
}

static void skip_whitespace(struct lexer *lexer) {
    while (isspace(lexer->ch)) {
        lexer_read_char(lexer);
    }
}

static void lexer_init(struct lexer *lexer, char *buffer,
                       unsigned int buffer_len) {
    lexer->buffer = buffer;
    lexer->buffer_len = buffer_len;
    lexer->pos = 0;
    lexer->read_pos = 0;
    lexer->ch = 0;
    lexer_read_char(lexer);
}

static struct token lexer_next_token(struct lexer *lexer) {
    skip_whitespace(lexer);

    if (lexer->ch == EOF) {
        lexer_read_char(lexer);
        return (struct token){.kind = END, .value = NULL};
    }
    if (lexer->ch == '=') {
        lexer_read_char(lexer);
        return (struct token){.kind = EQUAL, .value = NULL};
    }
    if (lexer->ch == '+') {
        lexer_read_char(lexer);
        return (struct token){.kind = PLUS, .value = NULL};
    }
    if (lexer->ch == '<') {
        lexer_read_char(lexer);
        return (struct token){.kind = LESS_THAN, .value = NULL};
    }
    if (lexer->ch == '"') {
        lexer_read_char(lexer);
        ds_string_slice slice = {.str = lexer->buffer + lexer->pos, .len = 0};
        while (lexer->ch != '"' && lexer->ch != EOF) {
            slice.len += 1;
            lexer_read_char(lexer);
        }
        if (lexer->ch == EOF) {
            return (struct token){.kind = INVALID, .value = NULL};
        }
        lexer_read_char(lexer);
        char *value = NULL;
        ds_string_slice_to_owned(&slice, &value);
        return (struct token){.kind = STRING, .value = value};
    }
    if (lexer->ch == ':') {
        lexer_read_char(lexer);
        ds_string_slice slice = {.str = lexer->buffer + lexer->pos, .len = 0};
        while (isalnum(lexer->ch) || lexer->ch == '_') {
            slice.len += 1;
            lexer_read_char(lexer);
        }
        char *value = NULL;
        ds_string_slice_to_owned(&slice, &value);
        return (struct token){.kind = LABEL, .value = value};
    }
    if (isdigit(lexer->ch)) {
        ds_string_slice slice = {.str = lexer->buffer + lexer->pos, .len = 0};
        while (isdigit(lexer->ch)) {
            slice.len += 1;
            lexer_read_char(lexer);
        }
        char *value = NULL;
        ds_string_slice_to_owned(&slice, &value);
        return (struct token){.kind = INT, .value = value};
    }
    if (isalnum(lexer->ch) || lexer->ch == '_') {
        ds_string_slice slice = {.str = lexer->buffer + lexer->pos, .len = 0};
        while (isalnum(lexer->ch) || lexer->ch == '_') {
            slice.len += 1;
            lexer_read_char(lexer);
        }
        char *value = NULL;
        ds_string_slice_to_owned(&slice, &value);
        if (strcmp(value, "input") == 0) {
            return (struct token){.kind = INPUT, .value = NULL};
        }
        if (strcmp(value, "output") == 0) {
            return (struct token){.kind = OUTPUT, .value = NULL};
        }
        if (strcmp(value, "goto") == 0) {
            return (struct token){.kind = GOTO, .value = NULL};
        }
        if (strcmp(value, "if") == 0) {
            return (struct token){.kind = IF, .value = NULL};
        }
        if (strcmp(value, "then") == 0) {
            return (struct token){.kind = THEN, .value = NULL};
        }
        return (struct token){.kind = IDENT, .value = value};
    }

    ds_string_slice slice = {.str = lexer->buffer + lexer->pos, .len = 1};
    char *value = NULL;
    ds_string_slice_to_owned(&slice, &value);
    lexer_read_char(lexer);
    return (struct token){.kind = INVALID, .value = value};
}

int lexer_tokenize(char *buffer, unsigned int length, ds_dynamic_array *tokens) {
    struct lexer lexer;
    lexer_init(&lexer, buffer, length);

    struct token token;
    do {
        token = lexer_next_token(&lexer);
        if (ds_dynamic_array_append(tokens, &token) != 0) {
            DS_PANIC("Failed to append token to array");
        }
    } while (token.kind != END);

    return 0;
}
