#include "ast.h"
#include <stdlib.h>

ASTNode *parse_expression(Lexer *l) {
    Token t = lexer_next(l);
    if (t.kind == TOK_INT) {
        int val = atoi(t.text);
        return ast_new_num(val);
    }
    return NULL;
}
