#include "ast.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

ASTNode *ast_new_num(int val) {
    ASTNode *n = (ASTNode *)calloc(1, sizeof(ASTNode));
    n->kind = AST_NUM;
    n->int_val = val;
    return n;
}

ASTNode *ast_new_binop(TokenKind op, ASTNode *l, ASTNode *r) {
    ASTNode *n = (ASTNode *)calloc(1, sizeof(ASTNode));
    n->kind = AST_BINOP;
    snprintf(n->name, sizeof(n->name), "op_%d", (int)op);
    n->left = l;
    n->right = r;
    return n;
}

ASTNode *ast_new_assign(const char *var, ASTNode *val) {
    ASTNode *n = (ASTNode *)calloc(1, sizeof(ASTNode));
    n->kind = AST_ASSIGN;
    strncpy(n->name, var, sizeof(n->name) - 1);
    n->right = val;
    return n;
}

void ast_print(ASTNode *node, int indent) {
    if (!node) return;
    for (int i = 0; i < indent; ++i) printf("  ");
    printf("ASTNode[%d]: %s (%d)\n", node->kind, node->name, node->int_val);
    ast_print(node->left, indent + 1);
    ast_print(node->right, indent + 1);
}

void ast_free(ASTNode *node) {
    if (!node) return;
    ast_free(node->left);
    ast_free(node->right);
    free(node);
}
