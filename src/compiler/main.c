#include "../include/alpha.h"
#include "../include/quad.h"
#include "../include/symtable.h"
#include "../include/t_code/generators.t_code.h"

SymbolTableEntry *alpha_symTable;

int main(int argc, char const *argv[]) {
    FILE *input_file = NULL;

    if (argc >= 2) {
        input_file = fopen(argv[1], "r");
        if (!input_file) {
            fprintf(stderr, "Error opening file: %s\n", argv[1]);
            return EXIT_FAILURE;
        }
        yyin = input_file;
    }

    alpha_symTable = alpha_sym_initialize();
    int result = yyparse();

    if (input_file) {
        fclose(input_file);
    }

    alpha_sym_print(alpha_symTable);

    generate_target_code();
    write_binary_file("test/phase4/output.abc");
    write_text_file("test/phase4/output.txt");

    freeStmts();

    return result;
}
