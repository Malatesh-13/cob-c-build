#include "ast.h"
#include "ir.h"
#include <stdio.h>

int main(int argc, char **argv) {
    (void)argc; (void)argv;
    log_info("Starting Benchmark Compiler Engine CLI...");
    Lexer l;
    lexer_init(&l, "x = 42 + 58;");
    Token t = lexer_next(&l);
    log_info("Token read: %s (kind %d)", t.text, t.kind);
    ASTNode *root = ast_new_num(100);
    ast_print(root, 0);
    ast_free(root);
    log_info("Compiler CLI completed successfully!");
    return 0;
}
