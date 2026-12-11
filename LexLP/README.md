# LexLP

LexLP es un analizador para programas escritos en el lenguaje LP. Integra tres fases: análisis léxico, análisis sintáctico y análisis semántico.

## Requisitos e instalación

- Compilador `g++` con soporte para C++17.
- Terminal UCRT64 de MSYS2 o una terminal equivalente.
- No se requieren bibliotecas externas.

Comprueba que el compilador está disponible:

```bash
g++ --version
```

## Organización del proyecto

| Archivo o carpeta | Función |
|---|---|
| `src/Lexer.h`, `src/Lexer.cpp` | Convierten el código fuente en tokens y detectan errores léxicos. |
| `src/Token.h`, `src/Token.cpp` | Definen tipo, lexema, línea y columna de cada token. |
| `src/Parser.h`, `src/Parser.cpp` | Comprueban la gramática mediante descenso recursivo y construyen el AST. |
| `src/AST.h` | Define los nodos del AST y permite imprimir el árbol. |
| `src/SemanticAnalyzer.h`, `src/SemanticAnalyzer.cpp` | Recorren el AST, comprueban declaraciones, ámbitos y tipos, y reportan errores semánticos. |
| `src/SymbolTable.h`, `src/SymbolTable.cpp` | Guardan identificadores léxicos y entradas semánticas con tipo, ancho, offset, contexto, ámbito y categoría. |
| `src/main_sintactico.cpp` | Lee el archivo `.lp`, ejecuta las tres fases y muestra los resultados. |
| `tests/` | Contiene programas LP válidos e inválidos. |
| `output/` | Contiene el ejecutable generado y puede contener salidas guardadas. |

## Compilación

Ejecutar desde la carpeta raíz del proyecto:

```bash
g++ -std=c++17 -Wall -Wextra -Isrc \
  src/main_sintactico.cpp src/Parser.cpp src/SemanticAnalyzer.cpp \
  src/Lexer.cpp src/Token.cpp src/SymbolTable.cpp \
  -o output/LexLP.exe
```

## Ejecución

```bash
./output/LexLP.exe tests/valido_completo.lp
```

Para analizar otro programa, sustituir la ruta del archivo `.lp`:

```bash
./output/LexLP.exe tests/error_no_declarada.lp
```

## Flujo del análisis

1. Se lee el archivo fuente `.lp`.
2. El lexer genera la lista de tokens y detecta errores léxicos.
3. El parser recibe los tokens, comprueba la sintaxis y construye el AST.
4. El analizador semántico recorre el AST, llena la tabla de símbolos y comprueba las reglas semánticas.
5. La consola muestra tokens, resultados de cada fase, AST, tabla de símbolos y errores encontrados.

Si una fase detecta errores, no se ejecutan las fases posteriores.

## Tabla de símbolos semántica

Cada declaración registra nombre, tipo, ancho, offset, contexto, ámbito y categoría. Los anchos definidos para LP son: `char = 1`, `boolean = 1`, `int = 4` y `float = 8`. El ancho de un arreglo se calcula multiplicando sus dimensiones por el ancho del tipo base.

La conversión implícita de `int` a `float` está permitida. La conversión implícita de `float` a `int` se rechaza.

## Pruebas

Los archivos de `tests/` incluyen programas válidos y casos de error por variable no declarada, declaración duplicada, tipos incompatibles, condición no booleana, índice no entero y argumentos incorrectos en una llamada.

## Especificaciones

**Curso:** Compiladores

**Proyecto:** LexLP

**Lenguaje:** C++

**Repositorio:** GitHub

**Integrantes:**

* Fatima Florez Gonzalez - fflorezg@ulasalle.edu.pe
* Allison Mayra Usedo Quispe - ausedoq@ulasalle.edu.pe
   
---

