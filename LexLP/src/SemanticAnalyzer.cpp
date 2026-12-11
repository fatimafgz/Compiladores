#include "SemanticAnalyzer.h"

#include <limits>
#include <sstream>
#include <string>

SemanticAnalyzer::SemanticAnalyzer(const NodoAST& raiz)
    : raiz(raiz),
      contextoActual(""),
      retornoActual(""),
      offsetActual(0),
      numeroAmbito(0) {
}

const NodoAST* SemanticAnalyzer::hijo(
    const NodoAST& nodo,
    std::size_t indice
) const {
    if (indice >= nodo.hijos.size()) {
        return nullptr;
    }

    return nodo.hijos[indice].get();
}

void SemanticAnalyzer::registrarError(
    const NodoAST& nodo,
    const std::string& mensaje
) {
    std::ostringstream salida;

    salida << "Error semantico";

    if (nodo.linea > 0) {
        salida << " en linea " << nodo.linea;

        if (nodo.columna > 0) {
            salida << ", columna " << nodo.columna;
        }
    }

    salida << ": " << mensaje;
    errores.push_back(salida.str());
}

int SemanticAnalyzer::anchoBase(const std::string& tipo) const {
    if (tipo == "char" || tipo == "boolean") return 1;
    if (tipo == "int") return 4;
    if (tipo == "float") return 8;
    return 0;
}

bool SemanticAnalyzer::numerico(const std::string& tipo) const {
    return tipo == "int" || tipo == "float";
}

bool SemanticAnalyzer::compatible(
    const std::string& destino,
    const std::string& origen
) const {
    if (destino == "<error>" || origen == "<error>") {
        return true; // Evita errores repetidos por el mismo problema.
    }

    if (destino == origen) {
        return true;
    }

    // Conversión implícita permitida por el anexo.
    return destino == "float" && origen == "int";
}

std::string SemanticAnalyzer::tipoDesdeAST(
    const NodoAST& tipo
) const {
    if (tipo.tipo == "TipoRetorno") {
        return tipo.valor;
    }

    const NodoAST* base = hijo(tipo, 0);
    const NodoAST* dimensiones = hijo(tipo, 1);

    if (base == nullptr) {
        return "<error>";
    }

    std::string resultado = base->valor;

    if (dimensiones != nullptr) {
        // Se recorre al revés para producir array(2, array(3, int)).
        for (auto it = dimensiones->hijos.rbegin();
             it != dimensiones->hijos.rend();
             ++it) {
            const NodoAST* tamano = hijo(**it, 0);

            if (tamano != nullptr) {
                resultado = "array(" + tamano->valor +
                            ", " + resultado + ")";
            }
        }
    }

    return resultado;
}

int SemanticAnalyzer::anchoDesdeAST(
    const NodoAST& tipo
) const {
    if (tipo.tipo == "TipoRetorno") {
        return 0;
    }

    const NodoAST* base = hijo(tipo, 0);
    const NodoAST* dimensiones = hijo(tipo, 1);

    if (base == nullptr) {
        return 0;
    }

    long long ancho = anchoBase(base->valor);

    if (dimensiones != nullptr) {
        for (const auto& dimension : dimensiones->hijos) {
            const NodoAST* tamano = hijo(*dimension, 0);

            if (tamano == nullptr) {
                return 0;
            }

            try {
                const long long cantidad = std::stoll(tamano->valor);

                if (cantidad <= 0 ||
                    ancho > std::numeric_limits<int>::max() / cantidad) {
                    return 0;
                }

                ancho *= cantidad;
            } catch (...) {
                return 0;
            }
        }
    }

    return static_cast<int>(ancho);
}

void SemanticAnalyzer::registrarFunciones(
    const NodoAST& lista
) {
    for (const auto& funcionPtr : lista.hijos) {
        const NodoAST& funcion = *funcionPtr;
        const NodoAST* retorno = hijo(funcion, 0);
        const NodoAST* nombre = hijo(funcion, 1);
        const NodoAST* parametros = hijo(funcion, 2);

        if (retorno == nullptr || nombre == nullptr) {
            continue;
        }

        EntradaSimbolo entrada;
        entrada.nombre = nombre->valor;
        entrada.tipo = tipoDesdeAST(*retorno);
        entrada.ancho = 0;
        entrada.offset = 0;
        entrada.contexto = "global";
        entrada.ambito = "global";
        entrada.categoria = "funcion";

        if (parametros != nullptr) {
            for (const auto& parametro : parametros->hijos) {
                const NodoAST* tipo = hijo(*parametro, 0);

                if (tipo != nullptr) {
                    entrada.tiposParametros.push_back(
                        tipoDesdeAST(*tipo)
                    );
                }
            }
        }

        if (!tabla.declarar(entrada)) {
            registrarError(
                *nombre,
                "la funcion '" + nombre->valor +
                "' ya fue declarada"
            );
        }
    }
}

void SemanticAnalyzer::analizarDeclaracion(
    const NodoAST& declaracion
) {
    const NodoAST* tipo = hijo(declaracion, 0);
    const NodoAST* nombres = hijo(declaracion, 1);

    if (tipo == nullptr || nombres == nullptr) {
        return;
    }

    const std::string nombreTipo = tipoDesdeAST(*tipo);
    const int ancho = anchoDesdeAST(*tipo);

    if (ancho <= 0) {
        registrarError(
            *tipo,
            "el tipo tiene un tamaño de arreglo invalido"
        );
        return;
    }

    for (const auto& identificador : nombres->hijos) {
        EntradaSimbolo entrada;
        entrada.nombre = identificador->valor;
        entrada.tipo = nombreTipo;
        entrada.ancho = ancho;
        entrada.offset = offsetActual;
        entrada.contexto = contextoActual;
        entrada.ambito = ambitos.back();
        entrada.categoria = "variable";

        if (!tabla.declarar(entrada)) {
            registrarError(
                *identificador,
                "el identificador '" + identificador->valor +
                "' ya fue declarado en este ambito"
            );
        } else {
            offsetActual += ancho;
        }
    }
}

void SemanticAnalyzer::analizarBloque(
    const NodoAST& bloque,
    bool crearAmbito
) {
    if (crearAmbito) {
        ++numeroAmbito;
        ambitos.push_back(
            contextoActual + "#bloque" +
            std::to_string(numeroAmbito)
        );
    }

    const NodoAST* declaraciones = hijo(bloque, 0);
    const NodoAST* comandos = hijo(bloque, 1);

    if (declaraciones != nullptr) {
        for (const auto& declaracion : declaraciones->hijos) {
            analizarDeclaracion(*declaracion);
        }
    }

    if (comandos != nullptr) {
        for (const auto& comando : comandos->hijos) {
            analizarComando(*comando);
        }
    }

    if (crearAmbito) {
        ambitos.pop_back();
    }
}

void SemanticAnalyzer::analizarFuncion(
    const NodoAST& funcion
) {
    const NodoAST* retorno = hijo(funcion, 0);
    const NodoAST* nombre = hijo(funcion, 1);
    const NodoAST* parametros = hijo(funcion, 2);
    const NodoAST* bloque = hijo(funcion, 3);

    if (retorno == nullptr || nombre == nullptr ||
        parametros == nullptr || bloque == nullptr) {
        return;
    }

    contextoActual = nombre->valor;
    retornoActual = tipoDesdeAST(*retorno);
    offsetActual = 0;
    ambitos.push_back(contextoActual);

    for (const auto& parametro : parametros->hijos) {
        const NodoAST* tipo = hijo(*parametro, 0);
        const NodoAST* id = hijo(*parametro, 1);

        if (tipo == nullptr || id == nullptr) {
            continue;
        }

        const int ancho = anchoDesdeAST(*tipo);

        if (ancho <= 0) {
            registrarError(*id, "el parametro tiene un tamaño invalido");
            continue;
        }

        EntradaSimbolo entrada;
        entrada.nombre = id->valor;
        entrada.tipo = tipoDesdeAST(*tipo);
        entrada.ancho = ancho;
        entrada.offset = offsetActual;
        entrada.contexto = contextoActual;
        entrada.ambito = ambitos.back();
        entrada.categoria = "parametro";

        if (!tabla.declarar(entrada)) {
            registrarError(
                *id,
                "el parametro '" + id->valor +
                "' ya fue declarado"
            );
        } else {
            offsetActual += ancho;
        }
    }

    // Parámetros y declaraciones del bloque principal de la función
    // comparten el mismo ámbito.
    analizarBloque(*bloque, false);
    ambitos.pop_back();
}

void SemanticAnalyzer::analizarPrincipal(
    const NodoAST& principal
) {
    const NodoAST* bloque = hijo(principal, 0);

    contextoActual = "main";
    retornoActual = "void";
    offsetActual = 0;
    ambitos.push_back("main");

    if (bloque != nullptr) {
        analizarBloque(*bloque, false);
    }

    ambitos.pop_back();
}

std::string SemanticAnalyzer::tipoIdentificador(
    const NodoAST& identificador,
    const NodoAST* indices
) {
    const EntradaSimbolo* entrada = tabla.buscarVisible(
        identificador.valor,
        ambitos
    );

    if (entrada == nullptr) {
        registrarError(
            identificador,
            "la variable '" + identificador.valor +
            "' no ha sido declarada"
        );
        return "<error>";
    }

    if (entrada->categoria == "funcion") {
        registrarError(
            identificador,
            "'" + identificador.valor +
            "' es una funcion, no una variable"
        );
        return "<error>";
    }

    std::string tipo = entrada->tipo;

    if (indices == nullptr) {
        indices = hijo(identificador, 0);
    }

    if (indices != nullptr) {
        for (const auto& indice : indices->hijos) {
            const NodoAST* expresionIndice = hijo(*indice, 0);

            if (expresionIndice != nullptr &&
                tipoExpresion(*expresionIndice) != "int") {
                registrarError(
                    *indice,
                    "el indice de un arreglo debe ser int"
                );
            }

            // Quita una dimensión: array(5, int) → int.
            if (tipo.rfind("array(", 0) != 0) {
                registrarError(
                    identificador,
                    "'" + identificador.valor +
                    "' tiene mas indices que dimensiones"
                );
                return "<error>";
            }

            const std::size_t coma = tipo.find(", ");

            if (coma == std::string::npos ||
                tipo.empty() || tipo.back() != ')') {
                return "<error>";
            }

            tipo = tipo.substr(
                coma + 2,
                tipo.size() - coma - 3
            );
        }
    }

    return tipo;
}

std::string SemanticAnalyzer::tipoLlamada(
    const NodoAST& llamada
) {
    const NodoAST* nombre = hijo(llamada, 0);
    const NodoAST* argumentos = hijo(llamada, 1);

    if (nombre == nullptr) {
        return "<error>";
    }

    const EntradaSimbolo* funcion =
        tabla.buscarFuncion(nombre->valor);

    if (funcion == nullptr) {
        registrarError(
            *nombre,
            "la funcion '" + nombre->valor +
            "' no ha sido declarada"
        );
        return "<error>";
    }

    const std::size_t cantidad =
        argumentos == nullptr ? 0 : argumentos->hijos.size();

    if (cantidad != funcion->tiposParametros.size()) {
        registrarError(
            *nombre,
            "la llamada a '" + nombre->valor +
            "' tiene una cantidad incorrecta de argumentos"
        );
    }

    if (argumentos != nullptr) {
        for (std::size_t i = 0; i < cantidad; ++i) {
            const std::string tipoArgumento =
                tipoExpresion(*argumentos->hijos[i]);

            if (i < funcion->tiposParametros.size() &&
                !compatible(
                    funcion->tiposParametros[i],
                    tipoArgumento
                )) {
                registrarError(
                    *argumentos->hijos[i],
                    "el argumento " + std::to_string(i + 1) +
                    " de '" + nombre->valor +
                    "' tiene tipo incompatible"
                );
            }
        }
    }

    return funcion->tipo;
}

std::string SemanticAnalyzer::tipoExpresion(
    const NodoAST& expresion
) {
    if (expresion.tipo == "Entero") return "int";
    if (expresion.tipo == "Decimal") return "float";
    if (expresion.tipo == "Texto") return "texto";

    if (expresion.tipo == "Identificador") {
        return tipoIdentificador(expresion);
    }

    if (expresion.tipo == "LlamadaFuncion") {
        return tipoLlamada(expresion);
    }

    if (expresion.tipo == "Unario") {
        const NodoAST* operando = hijo(expresion, 0);

        if (operando == nullptr) return "<error>";

        const std::string tipo = tipoExpresion(*operando);

        if (tipo == "<error>") return tipo;

        if (expresion.valor == "!") {
            if (tipo != "boolean") {
                registrarError(
                    expresion,
                    "el operador ! requiere boolean"
                );
                return "<error>";
            }

            return "boolean";
        }

        if (!numerico(tipo)) {
            registrarError(
                expresion,
                "el signo unario requiere un numero"
            );
            return "<error>";
        }

        return tipo;
    }

    if (expresion.tipo == "Binario") {
        const NodoAST* izquierda = hijo(expresion, 0);
        const NodoAST* derecha = hijo(expresion, 1);

        if (izquierda == nullptr || derecha == nullptr) {
            return "<error>";
        }

        const std::string tipoIzq = tipoExpresion(*izquierda);
        const std::string tipoDer = tipoExpresion(*derecha);
        const std::string& op = expresion.valor;

        if (tipoIzq == "<error>" || tipoDer == "<error>") {
            return "<error>";
        }

        if (op == "+" || op == "-" || op == "*" ||
            op == "/" || op == "%") {
            if (!numerico(tipoIzq) || !numerico(tipoDer)) {
                registrarError(
                    expresion,
                    "el operador '" + op +
                    "' requiere operandos numericos"
                );
                return "<error>";
            }

            return tipoIzq == "float" || tipoDer == "float"
                ? "float" : "int";
        }

        if (op == "&&" || op == "||") {
            if (tipoIzq != "boolean" ||
                tipoDer != "boolean") {
                registrarError(
                    expresion,
                    "el operador '" + op +
                    "' requiere operandos boolean"
                );
                return "<error>";
            }

            return "boolean";
        }

        if (op == "==" || op == "!=") {
            const bool compatibles =
                tipoIzq == tipoDer ||
                (numerico(tipoIzq) && numerico(tipoDer));

            if (!compatibles) {
                registrarError(
                    expresion,
                    "comparacion entre tipos incompatibles"
                );
                return "<error>";
            }

            return "boolean";
        }

        if (op == ">" || op == ">=" ||
            op == "<" || op == "<=") {
            if (!numerico(tipoIzq) || !numerico(tipoDer)) {
                registrarError(
                    expresion,
                    "la comparacion '" + op +
                    "' requiere operandos numericos"
                );
                return "<error>";
            }

            return "boolean";
        }
    }

    return "<error>";
}

void SemanticAnalyzer::analizarComando(
    const NodoAST& comando
) {
    if (comando.tipo == "Asignacion") {
        const EntradaSimbolo* destino = tabla.buscarVisible(
            comando.valor,
            ambitos
        );

        std::string tipoDestino = "<error>";

        if (destino == nullptr) {
            registrarError(
                comando,
                "la variable '" + comando.valor +
                "' no ha sido declarada"
            );
        } else {
            tipoDestino = destino->tipo;
        }

        const NodoAST* valor = hijo(comando, 0);

        if (valor != nullptr) {
            const std::string tipoValor = tipoExpresion(*valor);

            if (!compatible(tipoDestino, tipoValor)) {
                registrarError(
                    comando,
                    "no se puede asignar " + tipoValor +
                    " a " + tipoDestino
                );
            }
        }

        return;
    }

    if (comando.tipo == "Lectura") {
        for (const auto& termino : comando.hijos) {
            const NodoAST* id = hijo(*termino, 0);
            const NodoAST* indices = hijo(*termino, 1);

            if (id != nullptr) {
                tipoIdentificador(*id, indices);
            }
        }

        return;
    }

    if (comando.tipo == "Escritura") {
        for (const auto& termino : comando.hijos) {
            tipoExpresion(*termino);
        }

        return;
    }

    if (comando.tipo == "LlamadaFuncion") {
        tipoLlamada(comando);
        return;
    }

    if (comando.tipo == "Seleccion" ||
        comando.tipo == "Mientras") {
        const NodoAST* condicion = hijo(comando, 0);

        if (condicion != nullptr) {
            const std::string tipo = tipoExpresion(*condicion);

            if (tipo != "boolean" && tipo != "<error>") {
                registrarError(
                    *condicion,
                    "la condicion debe ser boolean"
                );
            }
        }

        for (std::size_t i = 1; i < comando.hijos.size(); ++i) {
            analizarBloque(*comando.hijos[i], true);
        }

        return;
    }

    if (comando.tipo == "Retorno") {
        const NodoAST* valor = hijo(comando, 0);

        if (valor == nullptr) return;

        const std::string tipoValor = tipoExpresion(*valor);

        if (retornoActual == "void") {
            registrarError(
                comando,
                "una funcion void no puede devolver un valor"
            );
        } else if (!compatible(retornoActual, tipoValor)) {
            registrarError(
                comando,
                "return debe devolver " + retornoActual +
                ", pero recibio " + tipoValor
            );
        }
    }
}

bool SemanticAnalyzer::analizar() {
    errores.clear();
    ambitos.clear();
    ambitos.push_back("global");

    const NodoAST* funciones = hijo(raiz, 0);
    const NodoAST* principal = hijo(raiz, 1);

    if (funciones != nullptr) {
        registrarFunciones(*funciones);

        for (const auto& funcion : funciones->hijos) {
            analizarFuncion(*funcion);
        }
    }

    if (principal != nullptr) {
        analizarPrincipal(*principal);
    }

    return errores.empty();
}

const SymbolTable& SemanticAnalyzer::getTablaSimbolos() const {
    return tabla;
}

const std::vector<std::string>&
SemanticAnalyzer::getErrores() const {
    return errores;
}