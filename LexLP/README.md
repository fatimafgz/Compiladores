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

En PowerShell la ruta se escribe con `\`:

```powershell
.\output\LexLP.exe tests\valido_completo.lp
```

> La carpeta `output/` debe existir antes de compilar. Si no existe, crearla con `mkdir output`.

## Lenguaje LP (resumen)

| Elemento | Sintaxis |
|---|---|
| Tipos | `int`, `float`, `boolean`, `char` y arreglos como `int[3]` |
| Estructura | Funciones opcionales seguidas de `void main() { ... }` |
| Declaración | `int edad;`, `float promedio;`, `int[3] valores;` |
| Asignación | `edad = 20;` |
| Llamada a función | `total = func sumar(5, 3);` |
| Condicional | `if (condicion) { ... } else { ... }` |
| Ciclo | `while (condicion) { ... }` |
| Retorno | `return expresion;` |
| Entrada / salida | `scanf(variable);` y `println("texto", variable);` |
| Comentarios | `// comentario` |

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

### Campos de la tabla

| Campo | Descripción |
|---|---|
| Nombre | Identificador declarado |
| Tipo | `int`, `float`, `boolean`, `char` o `array(n, tipo)` |
| Ancho | Bytes que ocupa el símbolo |
| Offset | Desplazamiento acumulado dentro de su función |
| Contexto | Función a la que pertenece (`global` para las funciones) |
| Ámbito | Bloque donde es visible |
| Categoría | `variable`, `parametro` o `funcion` |
| Parámetros | Solo para funciones: lista de tipos esperados, por ejemplo `(int, int)` |

Ejemplo de salida:

```text
Nombre | Tipo | Ancho | Offset | Contexto | Ambito | Categoria
sumar | int | 0 | 0 | global | global | funcion | Parametros: (int, int)
a | int | 4 | 0 | sumar | sumar | parametro
b | int | 4 | 4 | sumar | sumar | parametro
resultado | int | 4 | 8 | sumar | sumar | variable
```

## Reglas semánticas implementadas

| Regla | Mensaje de error |
|---|---|
| Variable usada sin declarar | `la variable 'x' no ha sido declarada` |
| Identificador duplicado en el mismo ámbito | `el identificador 'x' ya fue declarado en este ambito` |
| Función duplicada | `la funcion 'f' ya fue declarada` |
| Parámetro duplicado | `el parametro 'p' ya fue declarado` |
| Función no declarada | `la funcion 'f' no ha sido declarada` |
| Uso de una función como variable | `'f' es una funcion, no una variable` |
| Cantidad de argumentos incorrecta | `la llamada a 'f' tiene una cantidad incorrecta de argumentos` |
| Tipo de argumento incorrecto | `el argumento N de 'f' ...` |
| Asignación con tipos incompatibles | `no se puede asignar <tipo> a <tipo>` |
| Condición de `if` o `while` no booleana | `la condicion debe ser boolean` |
| Índice de arreglo no entero | `el indice de un arreglo debe ser int` |
| Más índices que dimensiones | `'v' tiene mas indices que dimensiones` |
| Tamaño de arreglo inválido | `el tipo tiene un tamaño de arreglo invalido` |
| Operador aritmético con operandos no numéricos | `el operador '+' requiere operandos numericos` |
| Operador lógico con operandos no booleanos | `el operador '&&' requiere operandos boolean` |
| Negación con operando no booleano | `el operador ! requiere boolean` |
| Comparación entre tipos incompatibles | `comparacion entre tipos incompatibles` |
| `return` con tipo distinto al de la función | `return debe devolver <tipo>, pero recibio <tipo>` |
| `return` con valor en función `void` | `una funcion void no puede devolver un valor` |

Todos los errores indican la línea y la columna: `Error semantico en linea L, columna C: ...`.

## Ejemplo de ejecución

Programa válido (`tests/valido_completo.lp`):

```text
===== ANALISIS SEMANTICO =====
Resultado: PROGRAMA SEMANTICAMENTE VALIDO
```

Programa con error (`tests/error_argumentos.lp`):

```text
===== ANALISIS SEMANTICO =====
- Error semantico en linea 9, columna 18: la llamada a 'sumar' tiene una cantidad incorrecta de argumentos
Resultado: PROGRAMA SEMANTICAMENTE INVALIDO
```

## Pruebas

Los archivos de `tests/` incluyen programas válidos y casos de error por variable no declarada, declaración duplicada, tipos incompatibles, condición no booleana, índice no entero y argumentos incorrectos en una llamada.

| Archivo | Qué verifica | Resultado esperado |
|---|---|---|
| `valido_completo.lp` | Funciones, arreglos, `if`, `while`, `scanf` y `println` | Semánticamente válido |
| `prueba_sintactica.lp` | Declaraciones, asignaciones y expresiones en `main` | Semánticamente válido |
| `error_argumentos.lp` | Llamada con cantidad incorrecta de argumentos | Error semántico |
| `prueba_errores.lp` | Número decimal inválido y carácter `@` | Error léxico |
| `prueba_fase1.lp` | Números válidos e inválidos (fase léxica) | Errores léxicos |
| `prueba_fase2.lp` | Programa sin estructura de `main` (fase sintáctica) | Errores sintácticos |
| `prueba_fase3.lp` | Sentencias sueltas fuera de `main` | Errores sintácticos |

Para ejecutar todas las pruebas de una vez:

```bash
for f in tests/*.lp; do echo "=== $f"; ./output/LexLP.exe "$f"; done
```

## Evidencias de ejecución

La carpeta `output/` guarda los resultados de las ejecuciones (tokens, tabla de símbolos y errores) que se muestran en el informe técnico.

## Especificaciones

**Curso:** Compiladores

**Proyecto:** LexLP

**Lenguaje:** C++

**Repositorio:** GitHub

**Integrantes:**

* Fatima Florez Gonzalez - fflorezg@ulasalle.edu.pe
* Allison Mayra Usedo Quispe - ausedoq@ulasalle.edu.pe
   
---

