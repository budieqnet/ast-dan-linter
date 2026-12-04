#include "parser.h"
#include <stdlib.h>
#include <ctype.h>
#include <string.h>

Lexer* lexer_create(const char* input) {
    Lexer* lexer = malloc(sizeof(Lexer));
    lexer->input = input;
    lexer->pos = 0;
    lexer->len = strlen(input);
    lexer->current_char = lexer->len > 0 ? input[0] : '\0';
    return lexer;
}

void lexer_destroy(Lexer* lexer) {
    free(lexer);
}

void lexer_advance(Lexer* lexer) {
    lexer->pos++;
    if (lexer->pos < lexer->len) {
        lexer->current_char = lexer->input[lexer->pos];
    } else {
        lexer->current_char = '\0';
    }
}

void lexer_skip_whitespace(Lexer* lexer) {
    while (lexer->current_char && isspace(lexer->current_char)) {
        lexer_advance(lexer);
    }
}

ASTNode* lexer_get_next_token(Lexer* lexer) {
    lexer_skip_whitespace(lexer);
    
    if (!lexer->current_char) {
        return NULL;
    }
    
    if (isdigit(lexer->current_char) || lexer->current_char == '.') {
        char buffer[64];
        int i = 0;
        while (lexer->current_char && (isdigit(lexer->current_char) || lexer->current_char == '.')) {
            buffer[i++] = lexer->current_char;
            lexer_advance(lexer);
        }
        buffer[i] = '\0';
        return create_number_node(atof(buffer));
    }
    
    if (isalpha(lexer->current_char)) {
        char var = lexer->current_char;
        lexer_advance(lexer);
        return create_variable_node(var);
    }
    
    switch (lexer->current_char) {
        case '+':
            lexer_advance(lexer);
            return create_binary_node(OP_ADD, NULL, NULL);
        case '-':
            lexer_advance(lexer);
            return create_binary_node(OP_SUB, NULL, NULL);
        case '*':
            lexer_advance(lexer);
            return create_binary_node(OP_MUL, NULL, NULL);
        case '/':
            lexer_advance(lexer);
            return create_binary_node(OP_DIV, NULL, NULL);
        case '=':
            lexer_advance(lexer);
            return create_binary_node(OP_EQ, NULL, NULL);
        case '(': {
            lexer_advance(lexer);
            ASTNode* node = malloc(sizeof(ASTNode));
            node->type = NODE_LPAREN;
            return node;
        }
        case ')': {
            lexer_advance(lexer);
            ASTNode* node = malloc(sizeof(ASTNode));
            node->type = NODE_RPAREN;
            return node;
        }
        default:
            lexer_advance(lexer);
            return NULL;
    }
}

Parser* parser_create(Lexer* lexer) {
    Parser* parser = malloc(sizeof(Parser));
    parser->lexer = lexer;
    parser->current_token = lexer_get_next_token(lexer);
    return parser;
}

void parser_destroy(Parser* parser) {
    free(parser);
}

/*
 * Maju ke token berikutnya. Token yang sedang dipakai TIDAK dibebaskan di sini,
 * karena token number/variable akan menjadi bagian dari AST (kepemilikannya
 * dipindahkan ke pohon). Token operator/parenthesis dibebaskan secara eksplisit
 * oleh pemanggil setelah nilainya diambil.
 */
static void parser_next(Parser* parser) {
    parser->current_token = lexer_get_next_token(parser->lexer);
}

/* Buang token saat ini (mis. operator yang tidak jadi bagian AST), lalu maju. */
static void parser_discard(Parser* parser) {
    if (parser->current_token) {
        free_ast(parser->current_token);
    }
    parser_next(parser);
}

ASTNode* parser_parse_factor(Parser* parser) {
    if (!parser->current_token) return NULL;
    
    ASTNode* token = parser->current_token;
    
    if (token->type == NODE_NUMBER) {
        parser_next(parser);
        /* Perkalian implisit: 2x */
        if (parser->current_token && parser->current_token->type == NODE_VARIABLE) {
            ASTNode* var_token = parser->current_token;
            parser_next(parser);
            return create_binary_node(OP_MUL, token, var_token);
        }
        /* Perkalian implisit: 2(x + 3) */
        if (parser->current_token && parser->current_token->type == NODE_LPAREN) {
            parser_discard(parser);
            ASTNode* inner = parser_parse_expression(parser);
            if (parser->current_token && parser->current_token->type == NODE_RPAREN) {
                parser_discard(parser);
            }
            return create_binary_node(OP_MUL, token, inner);
        }
        return token;
    }
    
    if (token->type == NODE_VARIABLE) {
        parser_next(parser);
        return token;
    }
    
    if (token->type == NODE_LPAREN) {
        parser_discard(parser);
        ASTNode* inner = parser_parse_expression(parser);
        if (parser->current_token && parser->current_token->type == NODE_RPAREN) {
            parser_discard(parser);
        }
        return inner;
    }
    
    if (token->type == NODE_BINARY_OP && token->data.binary.op == OP_SUB) {
        parser_discard(parser);
        ASTNode* operand = parser_parse_factor(parser);
        return create_unary_node(OP_SUB, operand);
    }
    
    if (token->type == NODE_BINARY_OP && token->data.binary.op == OP_ADD) {
        parser_discard(parser);
        return parser_parse_factor(parser);
    }
    
    return NULL;
}

ASTNode* parser_parse_term(Parser* parser) {
    ASTNode* node = parser_parse_factor(parser);
    
    while (parser->current_token && parser->current_token->type == NODE_BINARY_OP) {
        OpType op = parser->current_token->data.binary.op;
        if (op == OP_MUL || op == OP_DIV) {
            parser_discard(parser);
            ASTNode* right = parser_parse_factor(parser);
            node = create_binary_node(op, node, right);
        } else {
            break;
        }
    }
    
    return node;
}

ASTNode* parser_parse_expression(Parser* parser) {
    ASTNode* node = parser_parse_term(parser);
    
    while (parser->current_token && parser->current_token->type == NODE_BINARY_OP) {
        OpType op = parser->current_token->data.binary.op;
        if (op == OP_ADD || op == OP_SUB) {
            parser_discard(parser);
            ASTNode* right = parser_parse_term(parser);
            node = create_binary_node(op, node, right);
        } else {
            break;
        }
    }
    
    return node;
}

ASTNode* parser_parse_equation(Parser* parser) {
    ASTNode* left = parser_parse_expression(parser);
    
    if (parser->current_token && parser->current_token->type == NODE_BINARY_OP 
        && parser->current_token->data.binary.op == OP_EQ) {
        parser_discard(parser);
        ASTNode* right = parser_parse_expression(parser);
        return create_equation_node(left, right);
    }
    
    return left;
}

ASTNode* parser_parse(Parser* parser) {
    ASTNode* result = parser_parse_equation(parser);
    /* Sisa token (jika ada) bukan bagian dari AST, jadi dibebaskan. */
    if (parser->current_token) {
        free_ast(parser->current_token);
        parser->current_token = NULL;
    }
    return result;
}