
#ifndef SYMBOLTABLE_H
#define SYMBOLTABLE_H

#include <ostream>
#include <string>
#include <vector>

struct EntradaSimbolo {
    std::string nombre;
    std::string tipo;
    int ancho;
    int offset;
    std::string contexto;
    std::string ambito;
    std::string categoria;
    std::vector<std::string> tiposParametros;
};

class SymbolTable {
private:
    // Lista que ya utiliza el lexer.
    std::vector<std::string> identificadoresLexicos;

    // Entradas creadas durante el análisis semántico.
    std::vector<EntradaSimbolo> entradas;

public:
    // Interfaz original del lexer.
    int agregar(const std::string& lexema);
    int buscar(const std::string& lexema) const;
    void mostrar(std::ostream& salida) const;

    // Interfaz nueva para la fase semántica.
    bool declarar(const EntradaSimbolo& entrada);

    const EntradaSimbolo* buscarEnAmbito(
        const std::string& nombre,
        const std::string& ambito
    ) const;

    const EntradaSimbolo* buscarVisible(
        const std::string& nombre,
        const std::vector<std::string>& ambitos
    ) const;

    const EntradaSimbolo* buscarFuncion(
        const std::string& nombre
    ) const;

    void mostrarSemantica(std::ostream& salida) const;
};

#endif
