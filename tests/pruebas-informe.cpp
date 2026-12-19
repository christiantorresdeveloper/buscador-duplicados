#include "informe.hpp"

#include <catch2/catch_test_macros.hpp>

#include <sstream>

TEST_CASE("Los campos CSV se entrecomillan solo cuando hace falta", "[informe]") {
    CHECK(bd::campoCsv("normal") == "normal");
    CHECK(bd::campoCsv("con;punto y coma") == "\"con;punto y coma\"");
    CHECK(bd::campoCsv("dice \"hola\"") == "\"dice \"\"hola\"\"\"");
}

TEST_CASE("El CSV marca qué copia se conserva", "[informe]") {
    std::vector<bd::GrupoDuplicados> grupos{{10, {"a/uno.txt", "b/dos.txt"}}};
    std::ostringstream salida;
    bd::escribirCsv(salida, grupos);

    const std::string csv = salida.str();
    CHECK(csv.starts_with("\xEF\xBB\xBF" "grupo;tamano_bytes;accion;ruta\r\n"));
    CHECK(csv.find("1;10;conservar;a/uno.txt\r\n") != std::string::npos);
    CHECK(csv.find("1;10;duplicado;b/dos.txt\r\n") != std::string::npos);
}

TEST_CASE("El informe de consola resume el espacio recuperable", "[informe]") {
    bd::ResultadoComparacion r;
    r.grupos = {{2048, {"a.bin", "b.bin", "c.bin"}}};
    r.archivosLeidos = 3;
    std::ostringstream salida;
    bd::imprimirInforme(salida, r, 10);

    const std::string texto = salida.str();
    CHECK(texto.find("Archivos analizados: 10 (leídos: 3)") != std::string::npos);
    CHECK(texto.find("[conservar] a.bin") != std::string::npos);
    CHECK(texto.find("[duplicado] c.bin") != std::string::npos);
    CHECK(texto.find("1 grupos, 2 archivos sobrantes, 4,0 KB recuperables") != std::string::npos);
}

TEST_CASE("Sin duplicados lo dice claramente", "[informe]") {
    std::ostringstream salida;
    bd::imprimirInforme(salida, {}, 5);
    CHECK(salida.str().find("No se han encontrado duplicados.") != std::string::npos);
}
