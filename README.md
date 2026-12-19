# buscador-duplicados

[![CI](https://github.com/christiantorresdeveloper/buscador-duplicados/actions/workflows/ci.yml/badge.svg)](https://github.com/christiantorresdeveloper/buscador-duplicados/actions/workflows/ci.yml)
![C++20](https://img.shields.io/badge/C%2B%2B-20-blue)
![Licencia MIT](https://img.shields.io/badge/licencia-MIT-green)

Programa de consola en **C++20** que encuentra archivos con contenido idéntico (aunque tengan
distinto nombre o estén en carpetas distintas) y calcula cuánto espacio se puede liberar.
**Nunca borra nada**: como mucho mueve las copias sobrantes a una carpeta de cuarentena.

## El problema

Con los años se acumulan fotos del móvil copiadas varias veces, descargas repetidas
(`factura.pdf`, `factura (1).pdf`...) y copias de seguridad dentro de otras copias. Encontrarlas
a mano es imposible: tienen nombres distintos y están repartidas por todo el disco.

## Ejemplo

```text
> buscador-duplicados "C:\Users\christian\Datos" --min-tamano 100KB --csv informe.csv --mover "C:\Users\christian\Cuarentena" --simular

Analizando C:\Users\christian\Datos...
Archivos analizados: 5 (leídos: 5)

Grupo 1: 3 copias de 2,4 MB (se liberan 4,8 MB)
  [conservar] C:\Users\christian\Datos\Descargas\playa (1).jpg
  [duplicado] C:\Users\christian\Datos\Fotos\Copia del móvil\IMG_2025_0712.jpg
  [duplicado] C:\Users\christian\Datos\Fotos\Vacaciones 2025\playa.jpg

Grupo 2: 2 copias de 781,2 KB (se liberan 781,2 KB)
  [conservar] C:\Users\christian\Datos\Descargas\factura-luz (2).pdf
  [duplicado] C:\Users\christian\Datos\Descargas\factura-luz.pdf

Resumen: 2 grupos, 3 archivos sobrantes, 5,5 MB recuperables.
Tiempo: 176 ms
Informe CSV guardado en informe.csv

Simulación (no se ha movido nada):
  ...\Copia del móvil\IMG_2025_0712.jpg  ->  C:\Users\christian\Cuarentena\IMG_2025_0712.jpg
  ...\Vacaciones 2025\playa.jpg  ->  C:\Users\christian\Cuarentena\playa.jpg
  ...\Descargas\factura-luz.pdf  ->  C:\Users\christian\Cuarentena\factura-luz.pdf
Se moverían 3 archivos.
```

## Opciones

| Opción | Qué hace |
|---|---|
| `--min-tamano 100KB` | Ignora archivos más pequeños (acepta B, KB, MB, GB, con punto o coma decimal). |
| `--excluir NOMBRE` | No entra en carpetas con ese nombre (`.git`, `node_modules`...). Se puede repetir. |
| `--csv ARCHIVO` | Guarda el informe en CSV separado por `;`, listo para abrir en Excel. |
| `--mover CARPETA` | Mueve las copias sobrantes a una carpeta de cuarentena. |
| `--simular` | Junto a `--mover`, muestra qué se movería sin tocar nada. |

En cada grupo se conserva la primera ruta por orden alfabético. Si en la cuarentena ya existe un
archivo con el mismo nombre, se añade ` (2)`, ` (3)`... para no sobrescribir nada.

## Cómo funciona

Leer todos los archivos de un disco sería lentísimo, así que la búsqueda se hace en tres filtros,
de más barato a más caro:

1. **Por tamaño** (no lee nada): dos archivos de distinto tamaño no pueden ser iguales. La
   mayoría de archivos tienen un tamaño único y se descartan aquí sin abrirlos.
2. **Por hash**: a los que comparten tamaño se les calcula un hash
   [FNV-1a de 64 bits](http://www.isthe.com/chongo/tech/comp/fnv/), implementado en el
   proyecto, leyendo en bloques de 64 KB para no cargar archivos grandes en memoria.
3. **Byte a byte**: los que coinciden en hash se comparan completos. Así una colisión de hash
   nunca produce un falso positivo.

```text
src/
├── main.cpp         Punto de entrada y argumentos en UTF-8 en Windows
├── argumentos.*     Lectura y validación de opciones
├── escaner.*        Recorrido recursivo de carpetas y filtros
├── hash.*           FNV-1a y comparación byte a byte
├── comparador.*     Los tres filtros y la agrupación
├── informe.*        Informe de consola y CSV
├── cuarentena.*     Mover (o simular) sin sobrescribir
└── tamanos.*        "1,5 MB" <-> bytes y rutas en UTF-8
tests/               36 pruebas con Catch2
```

## Problemas típicos de C++ que resuelve este proyecto

La [encuesta oficial de desarrolladores C++ de 2026](https://isocpp.org/files/papers/CppDevSurvey-2026-summary.pdf)
sitúa entre las principales quejas la gestión de dependencias, la compilación y la seguridad
(comportamiento indefinido y errores de tiempo de vida). Así se tratan aquí:

| Problema típico | Solución en el proyecto |
|---|---|
| Dependencias difíciles de instalar | Cero librerías externas. Catch2 (solo para pruebas) lo descarga CMake con `FetchContent`. |
| "En mi PC compila" | `CMakePresets.json` y CI en GitHub Actions con GCC, Clang (Linux) y MSVC (Windows). |
| Fugas de memoria y punteros colgantes | RAII y contenedores estándar. No hay ni un `new` ni un `delete`. |
| Comportamiento indefinido | Avisos al máximo (`-Wall -Wextra -Wconversion...`, `/W4`) tratados como error, y pruebas con AddressSanitizer y UBSan en cada push. Ejemplo: `leerTamano` comprueba el rango antes de convertir un `double` a entero. |
| `std::filesystem` lanza excepciones con carpetas sin permiso | `skip_permission_denied` y las versiones con `std::error_code`; las rutas problemáticas se informan, no detienen el programa. |
| Tildes, eñes y espacios en Windows | Argumentos leídos en UTF-16 con `CommandLineToArgvW`, rutas como `std::filesystem::path` de principio a fin y consola en UTF-8. |
| Archivos enormes | Lectura por bloques de 64 KB: el consumo de memoria no depende del tamaño del archivo. |
| Contar dos veces el mismo archivo | No se siguen enlaces simbólicos. |

## Compilar y probar

Requisitos: CMake 3.24 o superior, Ninja y un compilador con C++20 (GCC 11+, Clang 14+,
MSVC 2022 o MinGW incluido con Qt).

```bash
cmake --preset release
cmake --build --preset release
ctest --preset release

# Ejecutar
./build/release/buscador-duplicados ~/Descargas --min-tamano 1MB
```

En Linux también se puede compilar con sanitizers:

```bash
cmake --preset sanitizers && cmake --build --preset sanitizers && ctest --preset sanitizers
```

En Windows sin Ninja basta con `cmake -S . -B build` y `cmake --build build --config Release`.
Cada ejecución de la CI publica además el `.exe` de Windows como artefacto descargable.

## Pruebas

Las pruebas crean carpetas temporales reales (y las borran al terminar) para cubrir:
carpeta vacía, archivos de 0 bytes, mismo tamaño con distinto contenido, mismo contenido con
distinto nombre, archivos mayores que un bloque de lectura, nombres con tildes, eñes y espacios,
carpetas excluidas, enlaces simbólicos, carpetas sin permiso, archivos borrados durante el
análisis, colisiones de nombre en la cuarentena, modo simulación y errores de uso.

## Licencia

MIT. Consulta [LICENSE](LICENSE).
