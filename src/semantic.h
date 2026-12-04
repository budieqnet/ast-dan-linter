#ifndef SEMANTIC_H
#define SEMANTIC_H

#include "ast.h"

typedef struct {
    double coefficient;
    double constant;
} LinearExpression;

LinearExpression analyze_expression(ASTNode* node, char variable);
double solve_linear_equation(ASTNode* equation_node, char variable);
void print_solution_steps(ASTNode* equation_node, char variable);

#endif