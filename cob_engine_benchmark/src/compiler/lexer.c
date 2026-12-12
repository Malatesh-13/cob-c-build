#include "lexer.h"
#include <ctype.h>
#include <string.h>

void lexer_init(Lexer *l, const char *src) {
    l->src = src ? src : "";
    l->cursor = 0;
    l->line = 1;
    l->col = 1;
}

Token lexer_next(Lexer *l) {
    Token tok;
    memset(&tok, 0, sizeof(tok));
    while (l->src[l->cursor] && isspace((unsigned char)l->src[l->cursor])) {
        if (l->src[l->cursor] == '\n') { l->line++; l->col = 1; }
        else l->col++;
        l->cursor++;
    }
    if (!l->src[l->cursor]) { tok.kind = TOK_EOF; return tok; }

    char c = l->src[l->cursor++];
    tok.line = l->line;
    tok.col = l->col++;
    if (isdigit((unsigned char)c)) {
        tok.kind = TOK_INT;
        tok.text[0] = c;
        int i = 1;
        while (isdigit((unsigned char)l->src[l->cursor]) && i < 63) {
            tok.text[i++] = l->src[l->cursor++];
        }
        tok.text[i] = '\0';
    } else if (isalpha((unsigned char)c) || c == '_') {
        tok.kind = TOK_IDENT;
        tok.text[0] = c;
        int i = 1;
        while ((isalnum((unsigned char)l->src[l->cursor]) || l->src[l->cursor] == '_') && i < 63) {
            tok.text[i++] = l->src[l->cursor++];
        }
        tok.text[i] = '\0';
    } else {
        switch (c) {
            case '+': tok.kind = TOK_PLUS; break;
            case '-': tok.kind = TOK_MINUS; break;
            case '*': tok.kind = TOK_STAR; break;
            case '/': tok.kind = TOK_SLASH; break;
            case '=': tok.kind = TOK_ASSIGN; break;
            case ';': tok.kind = TOK_SEMI; break;
            default:  tok.kind = TOK_EOF; break;
        }
    }
    return tok;
}
