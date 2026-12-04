#include "ast.h"

ASTNode* create_number_node(double value) {
    ASTNode* node = malloc(sizeof(ASTNode));
    node->type = NODE_NUMBER;
    node->data.number = value;
    return node;
}

ASTNode* create_variable_node(char var) {
    ASTNode* node = malloc(sizeof(ASTNode));
    node->type = NODE_VARIABLE;
    node->data.variable = var;
    return node;
}

ASTNode* create_binary_node(OpType op, ASTNode* left, ASTNode* right) {
    ASTNode* node = malloc(sizeof(ASTNode));
    node->type = NODE_BINARY_OP;
    node->data.binary.op = op;
    node->data.binary.left = left;
    node->data.binary.right = right;
    return node;
}

ASTNode* create_unary_node(OpType op, ASTNode* operand) {
    ASTNode* node = malloc(sizeof(ASTNode));
    node->type = NODE_UNARY_OP;
    node->data.unary.op = op;
    node->data.unary.operand = operand;
    return node;
}

ASTNode* create_equation_node(ASTNode* left, ASTNode* right) {
    ASTNode* node = malloc(sizeof(ASTNode));
    node->type = NODE_EQUATION;
    node->data.equation.left = left;
    node->data.equation.right = right;
    return node;
}

void free_ast(ASTNode* node) {
    if (!node) return;
    switch (node->type) {
        case NODE_BINARY_OP:
            free_ast(node->data.binary.left);
            free_ast(node->data.binary.right);
            break;
        case NODE_UNARY_OP:
            free_ast(node->data.unary.operand);
            break;
        case NODE_EQUATION:
            free_ast(node->data.equation.left);
            free_ast(node->data.equation.right);
            break;
        default:
            break;
    }
    free(node);
}

static void print_indent(int indent) {
    for (int i = 0; i < indent; i++) printf("  ");
}

static const char* op_to_str(OpType op) {
    switch (op) {
        case OP_ADD: return "+";
        case OP_SUB: return "-";
        case OP_MUL: return "*";
        case OP_DIV: return "/";
        case OP_EQ: return "=";
    }
    return "?";
}

void print_ast(ASTNode* node, int indent) {
    if (!node) return;
    print_indent(indent);
    switch (node->type) {
        case NODE_NUMBER:
            printf("NUMBER: %g\n", node->data.number);
            break;
        case NODE_VARIABLE:
            printf("VARIABLE: %c\n", node->data.variable);
            break;
        case NODE_BINARY_OP:
            printf("BINARY_OP: %s\n", op_to_str(node->data.binary.op));
            print_ast(node->data.binary.left, indent + 1);
            print_ast(node->data.binary.right, indent + 1);
            break;
        case NODE_UNARY_OP:
            printf("UNARY_OP: %s\n", op_to_str(node->data.unary.op));
            print_ast(node->data.unary.operand, indent + 1);
            break;
        case NODE_EQUATION:
            printf("EQUATION\n");
            print_ast(node->data.equation.left, indent + 1);
            print_ast(node->data.equation.right, indent + 1);
            break;
        case NODE_LPAREN:
            printf("LPAREN\n");
            break;
        case NODE_RPAREN:
            printf("RPAREN\n");
            break;
    }
}

/* --- Mencetak AST kembali menjadi ekspresi yang mudah dibaca --- */

static int node_precedence(ASTNode* node) {
    if (!node) return 10;
    if (node->type == NODE_BINARY_OP) {
        switch (node->data.binary.op) {
            case OP_ADD:
            case OP_SUB:
                return 1;
            case OP_MUL:
            case OP_DIV:
                return 2;
            default:
                return 0;
        }
    }
    if (node->type == NODE_UNARY_OP) return 3;
    return 4;
}

static void print_expression_prec(ASTNode* node, char variable, int parent_prec) {
    if (!node) return;

    switch (node->type) {
        case NODE_NUMBER:
            printf("%g", node->data.number);
            break;

        case NODE_VARIABLE:
            printf("%c", node->data.variable);
            break;

        case NODE_UNARY_OP: {
            int need_paren = node_precedence(node) < parent_prec;
            if (need_paren) printf("(");
            printf("-");
            /* Perkalian cukup ditulis -2x; penjumlahan butuh kurung -(x + 2). */
            if (node->data.unary.operand &&
                node->data.unary.operand->type == NODE_UNARY_OP) {
                print_expression_prec(node->data.unary.operand, variable, 4);
            } else {
                print_expression_prec(node->data.unary.operand, variable, 2);
            }
            if (need_paren) printf(")");
            break;
        }

        case NODE_BINARY_OP: {
            OpType op = node->data.binary.op;
            int prec = node_precedence(node);
            int need_paren = prec < parent_prec;

            if (need_paren) printf("(");

            if (op == OP_MUL) {
                ASTNode* left = node->data.binary.left;
                ASTNode* right = node->data.binary.right;

                /* Tampilkan perkalian implisit agar enak dibaca: 2x, 2(x + 3) */
                if (left && left->type == NODE_NUMBER && right &&
                    (right->type == NODE_VARIABLE || right->type == NODE_BINARY_OP ||
                     right->type == NODE_UNARY_OP)) {
                    printf("%g", left->data.number);
                    print_expression_prec(right, variable, 4);
                } else {
                    print_expression_prec(left, variable, prec);
                    printf("*");
                    print_expression_prec(right, variable, prec + 1);
                }
            } else {
                print_expression_prec(node->data.binary.left, variable, prec);

                switch (op) {
                    case OP_ADD: printf(" + "); break;
                    case OP_SUB: printf(" - "); break;
                    case OP_DIV: printf(" / "); break;
                    default:     printf(" ? "); break;
                }

                print_expression_prec(node->data.binary.right, variable, prec + 1);
            }

            if (need_paren) printf(")");
            break;
        }

        case NODE_EQUATION:
            print_expression_prec(node->data.equation.left, variable, 0);
            printf(" = ");
            print_expression_prec(node->data.equation.right, variable, 0);
            break;

        default:
            break;
    }
}

void print_expression(ASTNode* node, char variable) {
    print_expression_prec(node, variable, 0);
}