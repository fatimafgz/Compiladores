#include "SymbolTable.h"

int SymbolTable::buscar(const std::string& lexema) const {
    for (std::size_t i = 0; i < identificadoresLexicos.size(); ++i) {
        if (identificadoresLexicos[i] == lexema) {
            return static_cast<int>(i);
        }
    }

    return -1;
}

int SymbolTable::agregar(const std::string& lexema) {
    const int existente = buscar(lexema);

    if (existente != -1) {
        return existente;
    }

    identificadoresLexicos.push_back(lexema);
    return static_cast<int>(identificadoresLexicos.size() - 1);
}

void SymbolTable::mostrar(std::ostream& salida) const {
    salida << "===== IDENTIFICADORES DEL LEXER =====\n";

    for (std::size_t i = 0; i < identificadoresLexicos.size(); ++i) {
        salida << i << " -> " << identificadoresLexicos[i] << '\n';
    }
}

const EntradaSimbolo* SymbolTable::buscarEnAmbito(
    const std::string& nombre,
    const std::string& ambito
) const {
    for (const EntradaSimbolo& entrada : entradas) {
        if (entrada.nombre == nombre && entrada.ambito == ambito) {
            return &entrada;
        }
    }

    return nullptr;
}

bool SymbolTable::declarar(const EntradaSimbolo& entrada) {
    if (buscarEnAmbito(entrada.nombre, entrada.ambito) != nullptr) {
        return false;
    }

    entradas.push_back(entrada);
    return true;
}

const EntradaSimbolo* SymbolTable::buscarVisible(
    const std::string& nombre,
    const std::vector<std::string>& ambitos
) const {
    // Se busca desde el bloque actual hacia el exterior.
    for (auto it = ambitos.rbegin(); it != ambitos.rend(); ++it) {
        const EntradaSimbolo* encontrado = buscarEnAmbito(nombre, *it);

        if (encontrado != nullptr) {
            return encontrado;
        }
    }

    return nullptr;
}

const EntradaSimbolo* SymbolTable::buscarFuncion(
    const std::string& nombre
) const {
    const EntradaSimbolo* entrada = buscarEnAmbito(nombre, "global");

    if (entrada != nullptr && entrada->categoria == "funcion") {
        return entrada;
    }

    return nullptr;
}

void SymbolTable::mostrarSemantica(std::ostream& salida) const {
    salida << "===== TABLA DE SIMBOLOS SEMANTICA =====\n";
    salida << "Nombre | Tipo | Ancho | Offset | Contexto | Ambito | Categoria\n";

    for (const EntradaSimbolo& entrada : entradas) {
        salida << entrada.nombre << " | "
               << entrada.tipo << " | "
               << entrada.ancho << " | "
               << entrada.offset << " | "
               << entrada.contexto << " | "
               << entrada.ambito << " | "
               << entrada.categoria;

        if (entrada.categoria == "funcion") {
            salida << " | Parametros: (";

            for (std::size_t i = 0;
                 i < entrada.tiposParametros.size();
                 ++i) {
                if (i > 0) salida << ", ";
                salida << entrada.tiposParametros[i];
            }

            salida << ")";
        }

        salida << '\n';
    }
}
