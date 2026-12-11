#ifndef SEMANTIC_ANALYZER_H
#define SEMANTIC_ANALYZER_H

#include "AST.h"
#include "SymbolTable.h"

#include <string>
#include <vector>

class SemanticAnalyzer {
private:
    const NodoAST& raiz;
    SymbolTable tabla;
    std::vector<std::string> errores;

    // La pila permite encontrar declaraciones en bloques exteriores.
    std::vector<std::string> ambitos;

    std::string contextoActual;
    std::string retornoActual;
    int offsetActual;
    int numeroAmbito;

    const NodoAST* hijo(
        const NodoAST& nodo,
        std::size_t indice
    ) const;

    void registrarError(
        const NodoAST& nodo,
        const std::string& mensaje
    );

    std::string tipoDesdeAST(const NodoAST& tipo) const;
    int anchoDesdeAST(const NodoAST& tipo) const;
    int anchoBase(const std::string& tipo) const;
    bool compatible(
        const std::string& destino,
        const std::string& origen
    ) const;
    bool numerico(const std::string& tipo) const;

    void registrarFunciones(const NodoAST& lista);
    void analizarFuncion(const NodoAST& funcion);
    void analizarPrincipal(const NodoAST& principal);
    void analizarBloque(
        const NodoAST& bloque,
        bool crearAmbito
    );
    void analizarDeclaracion(const NodoAST& declaracion);
    void analizarComando(const NodoAST& comando);

    std::string tipoExpresion(const NodoAST& expresion);
    std::string tipoIdentificador(
        const NodoAST& identificador,
        const NodoAST* indices = nullptr
    );
    std::string tipoLlamada(const NodoAST& llamada);

public:
    explicit SemanticAnalyzer(const NodoAST& raiz);

    bool analizar();

    const SymbolTable& getTablaSimbolos() const;
    const std::vector<std::string>& getErrores() const;
};

#endif