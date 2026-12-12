#ifndef AST_H
#define AST_H
#include "lexer.h"
#include "ds.h"

typedef enum {
    AST_NUM,
    AST_VAR,
    AST_BINOP,
    AST_ASSIGN,
    AST_BLOCK,
    AST_FUNC
} ASTKind;

typedef struct ASTNode {
    ASTKind kind;
    char    name[64];
    int     int_val;
    struct ASTNode *left;
    struct ASTNode *right;
    Vector         *children;
} ASTNode;

ASTNode *ast_new_num(int val);
ASTNode *ast_new_binop(TokenKind op, ASTNode *l, ASTNode *r);
ASTNode *ast_new_assign(const char *var, ASTNode *val);
void     ast_print(ASTNode *node, int indent);
void     ast_free(ASTNode *node);

#endif
