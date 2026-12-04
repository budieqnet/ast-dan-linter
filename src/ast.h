#ifndef AST_H
#define AST_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

typedef enum {
    NODE_NUMBER,
    NODE_VARIABLE,
    NODE_BINARY_OP,
    NODE_UNARY_OP,
    NODE_EQUATION,
    NODE_LPAREN,
    NODE_RPAREN
} NodeType;

typedef enum {
    OP_ADD,
    OP_SUB,
    OP_MUL,
    OP_DIV,
    OP_EQ
} OpType;

typedef struct ASTNode {
    NodeType type;
    union {
        double number;
        char variable;
        struct {
            OpType op;
            struct ASTNode* left;
            struct ASTNode* right;
        } binary;
        struct {
            OpType op;
            struct ASTNode* operand;
        } unary;
        struct {
            struct ASTNode* left;
            struct ASTNode* right;
        } equation;
    } data;
} ASTNode;

ASTNode* create_number_node(double value);
ASTNode* create_variable_node(char var);
ASTNode* create_binary_node(OpType op, ASTNode* left, ASTNode* right);
ASTNode* create_unary_node(OpType op, ASTNode* operand);
ASTNode* create_equation_node(ASTNode* left, ASTNode* right);
void free_ast(ASTNode* node);
void print_ast(ASTNode* node, int indent);
void print_expression(ASTNode* node, char variable);

#endif