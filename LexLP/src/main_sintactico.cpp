#include "Lexer.h"
#include "Parser.h"
#include "SemanticAnalyzer.h"

#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>

int main(int argc, char* argv[]) {
    const std::string ruta =
        argc > 1 ? argv[1] : "tests/prueba_sintactica.lp";

    std::ifstream archivo(ruta);

    if (!archivo.is_open()) {
        std::cerr << "No se pudo abrir: " << ruta << '\n';
        return 1;
    }

    const std::string fuente(
        (std::istreambuf_iterator<char>(archivo)),
        std::istreambuf_iterator<char>()
    );

    Lexer lexer(fuente);
    const std::vector<Token> tokens = lexer.analizar();

    std::cout << "===== LISTA DE TOKENS =====\n";

    for (const Token& token : tokens) {
        std::cout << "<" << token.getTipo() << "> "
                  << token.getLexema()
                  << " (Linea: " << token.getLinea()
                  << ", Columna: " << token.getColumna()
                  << ")\n";
    }

std::cout << '\n';
lexer.getTablaSimbolos().mostrar(std::cout);


    std::cout << "\n===== ANALISIS LEXICO =====\n";

    if (!lexer.getErrores().empty()) {
        for (const std::string& error : lexer.getErrores()) {
            std::cout << "- " << error << '\n';
        }

        std::cout << "Resultado: INVALIDO\n";
        return 1;
    }

    std::cout << "Resultado: VALIDO\n";

    std::vector<Token> tokensParser;

    for (const Token& token : tokens) {
        if (token.getTipo() != "COMENT") {
            tokensParser.push_back(token);
        }
    }

    Parser parser(tokensParser);

    std::cout << "\n===== ANALISIS SINTACTICO =====\n";

    if (!parser.analizar()) {
        for (const std::string& error : parser.getErrores()) {
            std::cout << "- " << error << '\n';
        }

        std::cout << "Resultado: INVALIDO\n";
        return 1;
    }

    std::cout << "Resultado: VALIDO\n";

    if (parser.getAST() == nullptr) {
        std::cout << "No se genero el AST.\n";
        return 1;
    }

    std::cout << "\n===== AST =====\n";
    imprimirAST(*parser.getAST(), std::cout);

    SemanticAnalyzer semantico(*parser.getAST());
    const bool valido = semantico.analizar();

    std::cout << '\n';
    semantico.getTablaSimbolos().mostrarSemantica(std::cout);

    std::cout << "\n===== ANALISIS SEMANTICO =====\n";

    if (valido) {
        std::cout << "Resultado: PROGRAMA SEMANTICAMENTE VALIDO\n";
        return 0;
    }

    for (const std::string& error : semantico.getErrores()) {
        std::cout << "- " << error << '\n';
    }

    std::cout << "Resultado: PROGRAMA SEMANTICAMENTE INVALIDO\n";
    return 1;
}
