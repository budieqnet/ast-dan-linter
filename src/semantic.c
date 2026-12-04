#include "semantic.h"
#include <stdio.h>
#include <math.h>

LinearExpression analyze_expression(ASTNode* node, char variable) {
    LinearExpression result = {0.0, 0.0};
    
    if (!node) return result;
    
    switch (node->type) {
        case NODE_NUMBER:
            result.constant = node->data.number;
            break;
            
        case NODE_VARIABLE:
            if (node->data.variable == variable) {
                result.coefficient = 1.0;
            } else {
                result.constant = 0.0;
            }
            break;
            
        case NODE_UNARY_OP:
            if (node->data.unary.op == OP_SUB) {
                LinearExpression operand = analyze_expression(node->data.unary.operand, variable);
                result.coefficient = -operand.coefficient;
                result.constant = -operand.constant;
            }
            break;
            
        case NODE_BINARY_OP: {
            LinearExpression left = analyze_expression(node->data.binary.left, variable);
            LinearExpression right = analyze_expression(node->data.binary.right, variable);
            
            switch (node->data.binary.op) {
                case OP_ADD:
                    result.coefficient = left.coefficient + right.coefficient;
                    result.constant = left.constant + right.constant;
                    break;
                case OP_SUB:
                    result.coefficient = left.coefficient - right.coefficient;
                    result.constant = left.constant - right.constant;
                    break;
                case OP_MUL:
                    if (left.coefficient != 0 && right.coefficient != 0) {
                        fprintf(stderr, "Error: Non-linear equation (variable * variable)\n");
                    }
                    if (left.coefficient != 0) {
                        result.coefficient = left.coefficient * right.constant;
                        result.constant = left.constant * right.constant;
                    } else {
                        result.coefficient = right.coefficient * left.constant;
                        result.constant = right.constant * left.constant;
                    }
                    break;
                case OP_DIV:
                    if (right.coefficient != 0) {
                        fprintf(stderr, "Error: Division by variable not supported\n");
                    }
                    if (right.constant != 0) {
                        result.coefficient = left.coefficient / right.constant;
                        result.constant = left.constant / right.constant;
                    }
                    break;
                default:
                    break;
            }
            break;
        }
        default:
            break;
    }
    
    return result;
}

double solve_linear_equation(ASTNode* equation_node, char variable) {
    if (!equation_node || equation_node->type != NODE_EQUATION) {
        fprintf(stderr, "Error: Not a valid equation\n");
        return NAN;
    }
    
    LinearExpression left = analyze_expression(equation_node->data.equation.left, variable);
    LinearExpression right = analyze_expression(equation_node->data.equation.right, variable);
    
    double coeff = left.coefficient - right.coefficient;
    double constant = right.constant - left.constant;
    
    if (fabs(coeff) < 1e-10) {
        if (fabs(constant) < 1e-10) {
            fprintf(stderr, "Infinite solutions (0 = 0)\n");
            return NAN;
        } else {
            fprintf(stderr, "No solution (contradiction)\n");
            return NAN;
        }
    }
    
    return constant / coeff;
}

/*
 * Mencetak bentuk linear "a<variabel> + b" dengan tanda yang rapi,
 * misalnya: 3x - 7, x, -x, 5, 0.
 */
static void print_linear(double coefficient, double constant, char variable) {
    int printed = 0;

    if (fabs(coefficient) > 1e-12) {
        if (fabs(coefficient - 1.0) < 1e-12) {
            printf("%c", variable);
        } else if (fabs(coefficient + 1.0) < 1e-12) {
            printf("-%c", variable);
        } else {
            printf("%g%c", coefficient, variable);
        }
        printed = 1;
    }

    if (fabs(constant) > 1e-12 || !printed) {
        if (printed) {
            printf(constant >= 0 ? " + %g" : " - %g", fabs(constant));
        } else {
            printf("%g", constant);
        }
    }
}

void print_solution_steps(ASTNode* equation_node, char variable) {
    if (!equation_node || equation_node->type != NODE_EQUATION) {
        printf("Persamaan tidak valid: tanda '=' tidak ditemukan.\n");
        return;
    }
    
    LinearExpression left = analyze_expression(equation_node->data.equation.left, variable);
    LinearExpression right = analyze_expression(equation_node->data.equation.right, variable);
    
    printf("\n=== Langkah Penyelesaian ===\n");
    
    /* Langkah 1: persamaan awal, dicetak langsung dari AST. */
    printf("\nLangkah 1: Tulis persamaan awal\n");
    printf("  ");
    print_expression(equation_node, variable);
    printf("\n");
    
    /* Langkah 2: ringkas tiap ruas menjadi bentuk a<variabel> + b. */
    printf("\nLangkah 2: Sederhanakan tiap ruas menjadi bentuk a%c + b\n", variable);
    printf("  Ruas kiri  : ");
    print_linear(left.coefficient, left.constant, variable);
    printf("\n  Ruas kanan : ");
    print_linear(right.coefficient, right.constant, variable);
    printf("\n");
    
    /* Langkah 3: pindahkan seluruh suku variabel ke ruas kiri. */
    printf("\nLangkah 3: Kumpulkan suku %c di ruas kiri\n", variable);
    if (fabs(right.coefficient) > 1e-12) {
        if (right.coefficient > 0) {
            printf("  Kurangi kedua ruas dengan ");
            print_linear(right.coefficient, 0.0, variable);
        } else {
            printf("  Tambahkan ");
            print_linear(-right.coefficient, 0.0, variable);
            printf(" ke kedua ruas");
        }
        printf("\n");
    } else {
        printf("  Tidak ada suku %c di ruas kanan, ruas kiri tetap.\n", variable);
    }
    
    double coeff = left.coefficient - right.coefficient;
    printf("  ");
    print_linear(coeff, left.constant, variable);
    printf(" = %g\n", right.constant);
    
    /* Langkah 4: pindahkan konstanta ke ruas kanan. */
    printf("\nLangkah 4: Pindahkan konstanta ke ruas kanan\n");
    if (fabs(left.constant) > 1e-12) {
        if (left.constant > 0) {
            printf("  Kurangi kedua ruas dengan %g\n", left.constant);
        } else {
            printf("  Tambahkan %g ke kedua ruas\n", fabs(left.constant));
        }
    } else {
        printf("  Tidak ada konstanta di ruas kiri, ruas kanan tetap.\n");
    }
    
    double constant = right.constant - left.constant;
    printf("  ");
    print_linear(coeff, 0.0, variable);
    printf(" = %g\n", constant);
    
    /* Langkah 5: bagi dengan koefisien variabel. */
    if (fabs(coeff) < 1e-12) {
        printf("\nLangkah 5: Koefisien %c bernilai 0\n", variable);
        if (fabs(constant) < 1e-12) {
            printf("  0 = 0 -> persamaan selalu benar (tak hingga banyak solusi).\n");
        } else {
            printf("  0 = %g -> persamaan tidak mungkin (tidak ada solusi).\n", constant);
        }
        return;
    }
    
    double solution = constant / coeff;
    
    printf("\nLangkah 5: ");
    if (fabs(coeff - 1.0) < 1e-12) {
        printf("Koefisien %c sudah 1, jadi nilai %c langsung diperoleh\n", variable, variable);
        printf("  %c = %.4g\n", variable, solution);
    } else if (fabs(coeff + 1.0) < 1e-12) {
        printf("Kalikan kedua ruas dengan -1\n");
        printf("  %c = %.4g\n", variable, solution);
    } else {
        printf("Bagi kedua ruas dengan %g\n", coeff);
        printf("  %c = %g / %g\n", variable, constant, coeff);
        printf("  %c = %.4g\n", variable, solution);
    }
    
    printf("\nLangkah 6: Selesai\n");
    printf("  Nilai %c yang memenuhi persamaan adalah %c = %.4g\n",
           variable, variable, solution);
}