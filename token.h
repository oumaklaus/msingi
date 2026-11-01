#ifndef TOKEN_H
#define TOKEN_H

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
    INVALID,
    END
};

struct token {
    enum token_kind kind;
    char *value;
};

const char *show_token_kind(enum token_kind kind);

#endif
