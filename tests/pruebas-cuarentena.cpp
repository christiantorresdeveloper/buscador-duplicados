#include "carpeta-temporal.hpp"
#include "comparador.hpp"
#include "cuarentena.hpp"
#include "escaner.hpp"

#include <catch2/catch_test_macros.hpp>

namespace fs = std::filesystem;

TEST_CASE("La simulación no modifica nada", "[cuarentena]") {
    CarpetaTemporal tmp;
    const auto a = tmp.crear("datos/a.txt", "igual");
    const auto b = tmp.crear("datos/b.txt", "igual");
    const auto grupos = bd::buscarDuplicados(bd::escanear(tmp.ruta() / "datos", {}).archivos).grupos;
    const auto destino = tmp.ruta() / "cuarentena";

    const auto r = bd::moverACuarentena(grupos, destino, true);
    REQUIRE(r.movidos.size() == 1);
    CHECK(r.movidos.front().origen == b);
    CHECK(fs::exists(a));
    CHECK(fs::exists(b));
    CHECK_FALSE(fs::exists(destino));
}

TEST_CASE("Mueve las copias sobrantes y conserva la primera", "[cuarentena]") {
    CarpetaTemporal tmp;
    const auto a = tmp.crear("datos/a.txt", "igual");
    const auto b = tmp.crear("datos/b.txt", "igual");
    const auto c = tmp.crear("datos/c.txt", "igual");
    const auto grupos = bd::buscarDuplicados(bd::escanear(tmp.ruta() / "datos", {}).archivos).grupos;
    const auto destino = tmp.ruta() / "cuarentena";

    const auto r = bd::moverACuarentena(grupos, destino, false);
    CHECK(r.errores.empty());
    CHECK(r.movidos.size() == 2);
    CHECK(fs::exists(a));
    CHECK_FALSE(fs::exists(b));
    CHECK_FALSE(fs::exists(c));
    CHECK(fs::exists(destino / "b.txt"));
    CHECK(fs::exists(destino / "c.txt"));
}

TEST_CASE("No sobrescribe archivos con el mismo nombre en cuarentena", "[cuarentena]") {
    CarpetaTemporal tmp;
    tmp.crear("datos/uno/foto.jpg", "igual");
    tmp.crear("datos/dos/foto.jpg", "igual");
    tmp.crear("datos/tres/foto.jpg", "igual");
    tmp.crear("cuarentena/foto.jpg", "ya estaba");
    const auto grupos = bd::buscarDuplicados(bd::escanear(tmp.ruta() / "datos", {}).archivos).grupos;
    const auto destino = tmp.ruta() / "cuarentena";

    const auto r = bd::moverACuarentena(grupos, destino, false);
    CHECK(r.errores.empty());
    REQUIRE(r.movidos.size() == 2);
    CHECK(fs::exists(destino / "foto (2).jpg"));
    CHECK(fs::exists(destino / "foto (3).jpg"));
    CHECK(fs::file_size(destino / "foto.jpg") == 9);  // El que ya estaba sigue intacto.
}

TEST_CASE("En simulación tampoco se repiten nombres de destino", "[cuarentena]") {
    CarpetaTemporal tmp;
    tmp.crear("datos/uno/foto.jpg", "igual");
    tmp.crear("datos/dos/foto.jpg", "igual");
    tmp.crear("datos/tres/foto.jpg", "igual");
    const auto grupos = bd::buscarDuplicados(bd::escanear(tmp.ruta() / "datos", {}).archivos).grupos;

    const auto r = bd::moverACuarentena(grupos, tmp.ruta() / "cuarentena", true);
    REQUIRE(r.movidos.size() == 2);
    CHECK(r.movidos[0].destino != r.movidos[1].destino);
}
