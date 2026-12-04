#include "ast.h"
#include "parser.h"
#include "semantic.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

void print_usage(const char* program_name) {
    printf("Penggunaan: %s \"persamaan\"\n", program_name);
    printf("Contoh: %s \"2x+5=9\"\n", program_name);
    printf("        %s \"3*x - 7 = 2*x + 5\"\n", program_name);
    printf("\nOperator yang didukung: +, -, *, /, =\n");
    printf("Variabel: huruf tunggal (x, y, z, dll)\n");
}

char detect_variable(const char* input) {
    for (int i = 0; input[i]; i++) {
        if (isalpha(input[i])) {
            return input[i];
        }
    }
    return 'x';
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        print_usage(argv[0]);
        return 1;
    }
    
    char* input = argv[1];
    char variable = detect_variable(input);
    
    printf("Input: %s\n", input);
    printf("Variabel terdeteksi: %c\n", variable);
    
    /* Bangun AST dari input, lalu seluruh penyelesaian dilakukan lewat AST. */
    Lexer* lexer = lexer_create(input);
    Parser* parser = parser_create(lexer);
    
    ASTNode* ast = parser_parse(parser);
    
    if (!ast) {
        printf("Error: Gagal memparsing persamaan\n");
        parser_destroy(parser);
        lexer_destroy(lexer);
        return 1;
    }
    
    if (ast->type != NODE_EQUATION) {
        printf("Error: Input bukan persamaan (tidak ada tanda '=')\n");
        free_ast(ast);
        parser_destroy(parser);
        lexer_destroy(lexer);
        return 1;
    }
    
    /* Langkah demi langkah, diturunkan dari AST melalui modul semantic. */
    print_solution_steps(ast, variable);
    
    double solution = solve_linear_equation(ast, variable);
    
    if (!isnan(solution)) {
        printf("\n=== Hasil Akhir ===\n");
        printf("%c = %.4g\n", variable, solution);
        
        printf("\n=== Verifikasi ===\n");
        LinearExpression left = analyze_expression(ast->data.equation.left, variable);
        LinearExpression right = analyze_expression(ast->data.equation.right, variable);
        double left_val = left.coefficient * solution + left.constant;
        double right_val = right.coefficient * solution + right.constant;
        printf("Substitusi %c = %.4g ke kedua ruas:\n", variable, solution);
        printf("  Kiri  : %.4g\n", left_val);
        printf("  Kanan : %.4g\n", right_val);
        printf("  Status: %s\n", fabs(left_val - right_val) < 1e-9 ? "BENAR" : "SALAH");
    }
    
    free_ast(ast);
    parser_destroy(parser);
    lexer_destroy(lexer);
    
    return 0;
}