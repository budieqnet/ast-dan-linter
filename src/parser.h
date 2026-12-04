#ifndef PARSER_H
#define PARSER_H

#include "ast.h"

typedef struct {
    const char* input;
    int pos;
    int len;
    char current_char;
} Lexer;

typedef struct {
    Lexer* lexer;
    ASTNode* current_token;
} Parser;

Lexer* lexer_create(const char* input);
void lexer_destroy(Lexer* lexer);
void lexer_advance(Lexer* lexer);
void lexer_skip_whitespace(Lexer* lexer);
ASTNode* lexer_get_next_token(Lexer* lexer);

Parser* parser_create(Lexer* lexer);
void parser_destroy(Parser* parser);
ASTNode* parser_parse(Parser* parser);
ASTNode* parser_parse_expression(Parser* parser);
ASTNode* parser_parse_term(Parser* parser);
ASTNode* parser_parse_factor(Parser* parser);
ASTNode* parser_parse_equation(Parser* parser);

#endif