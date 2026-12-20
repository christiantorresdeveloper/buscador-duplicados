include(FetchContent)

# Catch2 se descarga y compila con el proyecto: no hay que instalar nada a mano.
FetchContent_Declare(
    Catch2
    GIT_REPOSITORY https://github.com/catchorg/Catch2.git
    GIT_TAG v3.7.1
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(Catch2)

add_executable(pruebas
    carpeta-temporal.hpp
    pruebas-hash.cpp
    pruebas-escaner.cpp
    pruebas-comparador.cpp
    pruebas-tamanos.cpp
    pruebas-informe.cpp
    pruebas-cuarentena.cpp
    pruebas-argumentos.cpp)
target_link_libraries(pruebas PRIVATE nucleo Catch2::Catch2WithMain)

if(WIN32)
    # En Windows, CTest pasaría los nombres de las pruebas (con tildes) por la línea de
    # comandos en la página de códigos local y Catch2 no los encontraría: se ejecutan todas juntas.
    add_test(NAME pruebas COMMAND pruebas)
else()
    include(Catch)
    catch_discover_tests(pruebas)
endif()
