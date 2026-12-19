#include "carpeta-temporal.hpp"
#include "tamanos.hpp"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("Formatea tamaños legibles", "[tamanos]") {
    CHECK(bd::formatearTamano(0) == "0 B");
    CHECK(bd::formatearTamano(1023) == "1023 B");
    CHECK(bd::formatearTamano(1024) == "1,0 KB");
    CHECK(bd::formatearTamano(1536) == "1,5 KB");
    CHECK(bd::formatearTamano(5ULL * 1024 * 1024 * 1024) == "5,0 GB");
}

TEST_CASE("Lee tamaños escritos por el usuario", "[tamanos]") {
    CHECK(bd::leerTamano("500") == 500U);
    CHECK(bd::leerTamano("100KB") == 102400U);
    CHECK(bd::leerTamano("100kb") == 102400U);
    CHECK(bd::leerTamano("1.5MB") == 1572864U);
    CHECK(bd::leerTamano("1,5MB") == 1572864U);
    CHECK(bd::leerTamano("2 GB") == 2147483648U);
    CHECK(bd::leerTamano("3K") == 3072U);
}

TEST_CASE("Rechaza tamaños no válidos", "[tamanos]") {
    CHECK_FALSE(bd::leerTamano("").has_value());
    CHECK_FALSE(bd::leerTamano("MB").has_value());
    CHECK_FALSE(bd::leerTamano("10XB").has_value());
    CHECK_FALSE(bd::leerTamano("-5").has_value());
    // Un número enorme no debe provocar comportamiento indefinido al convertirlo.
    CHECK_FALSE(bd::leerTamano("99999999999999999999999GB").has_value());
}

TEST_CASE("Las rutas se convierten a UTF-8 sin perder caracteres", "[tamanos]") {
    const auto ruta = u8ruta(u8"Año/ñandú €.txt");
    CHECK(bd::aTexto(ruta).find("\xC3\xB1" "and\xC3\xBA \xE2\x82\xAC.txt") != std::string::npos);
}
