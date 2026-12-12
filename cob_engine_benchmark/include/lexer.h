#ifndef LEXER_H
#define LEXER_H
#include "core.h"

typedef enum {
    TOK_EOF,
    TOK_IDENT,
    TOK_INT,
    TOK_STRING,
    TOK_PLUS,
    TOK_MINUS,
    TOK_STAR,
    TOK_SLASH,
    TOK_ASSIGN,
    TOK_SEMI
} TokenKind;

typedef struct {
    TokenKind kind;
    char      text[64];
    int       line;
    int       col;
} Token;

typedef struct {
    const char *src;
    size_t      cursor;
    int         line;
    int         col;
} Lexer;

void  lexer_init(Lexer *l, const char *src);
Token lexer_next(Lexer *l);

#endif
