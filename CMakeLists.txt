cmake_minimum_required(VERSION 3.24)

project(buscador-duplicados
    VERSION 1.0.0
    DESCRIPTION "Encuentra archivos con contenido idéntico y calcula el espacio que se puede liberar"
    LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(BD_AVISOS_COMO_ERRORES "Tratar los avisos del compilador como errores" ON)
option(BD_SANITIZERS "Compilar con AddressSanitizer y UndefinedBehaviorSanitizer (GCC/Clang)" OFF)
option(BD_TESTS "Compilar las pruebas" ON)

# Opciones comunes para todo el código del proyecto (no se aplican a Catch2).
add_library(opciones-proyecto INTERFACE)
if(MSVC)
    target_compile_options(opciones-proyecto INTERFACE /W4 /permissive- /utf-8)
    if(BD_AVISOS_COMO_ERRORES)
        target_compile_options(opciones-proyecto INTERFACE /WX)
    endif()
else()
    target_compile_options(opciones-proyecto INTERFACE
        -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion
        -Wnon-virtual-dtor -Wold-style-cast -Wnull-dereference)
    if(BD_AVISOS_COMO_ERRORES)
        target_compile_options(opciones-proyecto INTERFACE -Werror)
    endif()
    if(BD_SANITIZERS)
        target_compile_options(opciones-proyecto INTERFACE
            -fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all)
        target_link_options(opciones-proyecto INTERFACE -fsanitize=address,undefined)
    endif()
endif()

# Toda la lógica va en una biblioteca para poder probarla sin pasar por main().
add_library(nucleo STATIC
    src/hash.cpp
    src/escaner.cpp
    src/comparador.cpp
    src/informe.cpp
    src/cuarentena.cpp
    src/tamanos.cpp
    src/argumentos.cpp)
target_include_directories(nucleo PUBLIC src)
target_link_libraries(nucleo PUBLIC opciones-proyecto)

add_executable(buscador-duplicados src/main.cpp)
target_link_libraries(buscador-duplicados PRIVATE nucleo)
if(WIN32)
    target_link_libraries(buscador-duplicados PRIVATE shell32)
endif()

install(TARGETS buscador-duplicados RUNTIME DESTINATION bin)

if(BD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
