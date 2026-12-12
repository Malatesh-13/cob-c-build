#include "ast.h"

bool typecheck_node(ASTNode *n) {
    if (!n) return true;
    return typecheck_node(n->left) && typecheck_node(n->right);
}
