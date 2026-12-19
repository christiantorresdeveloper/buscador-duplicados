#include "carpeta-temporal.hpp"
#include "escaner.hpp"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>

namespace fs = std::filesystem;

namespace {

bool contiene(const bd::ResultadoEscaneo& r, const fs::path& ruta) {
    return std::any_of(r.archivos.begin(), r.archivos.end(),
                       [&](const bd::Archivo& a) { return a.ruta == ruta; });
}

}  // namespace

TEST_CASE("Una carpeta vacía no tiene archivos", "[escaner]") {
    CarpetaTemporal tmp;
    const auto r = bd::escanear(tmp.ruta(), {});
    CHECK(r.archivos.empty());
    CHECK(r.inaccesibles.empty());
}

TEST_CASE("Recorre subcarpetas y guarda el tamaño", "[escaner]") {
    CarpetaTemporal tmp;
    const auto a = tmp.crear("a.txt", "12345");
    const auto b = tmp.crear("sub/otra/b.txt", "123");

    const auto r = bd::escanear(tmp.ruta(), {});
    REQUIRE(r.archivos.size() == 2);
    CHECK(contiene(r, a));
    CHECK(contiene(r, b));
    for (const auto& archivo : r.archivos) {
        CHECK(archivo.tamano == (archivo.ruta == a ? 5U : 3U));
    }
}

TEST_CASE("Los archivos vacíos se ignoran por defecto", "[escaner]") {
    CarpetaTemporal tmp;
    tmp.crear("vacio.txt", "");
    CHECK(bd::escanear(tmp.ruta(), {}).archivos.empty());
}

TEST_CASE("Respeta el tamaño mínimo", "[escaner]") {
    CarpetaTemporal tmp;
    tmp.crear("pequeno.txt", "12");
    const auto grande = tmp.crear("grande.txt", "1234567890");

    bd::OpcionesEscaneo opciones;
    opciones.tamanoMinimo = 10;
    const auto r = bd::escanear(tmp.ruta(), opciones);
    REQUIRE(r.archivos.size() == 1);
    CHECK(r.archivos.front().ruta == grande);
}

TEST_CASE("No entra en las carpetas excluidas", "[escaner]") {
    CarpetaTemporal tmp;
    const auto dentro = tmp.crear("src/codigo.cpp", "x");
    tmp.crear("node_modules/libreria/index.js", "x");
    tmp.crear(".git/objects/abc", "x");

    bd::OpcionesEscaneo opciones;
    opciones.carpetasExcluidas = {"node_modules", ".git"};
    const auto r = bd::escanear(tmp.ruta(), opciones);
    REQUIRE(r.archivos.size() == 1);
    CHECK(r.archivos.front().ruta == dentro);
}

TEST_CASE("Funciona con espacios, tildes y eñes", "[escaner]") {
    CarpetaTemporal tmp;
    const auto ruta = tmp.crear(u8ruta(u8"proyectos para github/Fotos de España/año 2026 ñandú.jpg"), "foto");

    const auto r = bd::escanear(tmp.ruta(), {});
    REQUIRE(r.archivos.size() == 1);
    CHECK(r.archivos.front().ruta == ruta);
}

TEST_CASE("Una carpeta que no existe se informa como inaccesible", "[escaner]") {
    CarpetaTemporal tmp;
    const auto r = bd::escanear(tmp.ruta() / "no-existe", {});
    CHECK(r.archivos.empty());
    CHECK(r.inaccesibles.size() == 1);
}

#ifndef _WIN32
TEST_CASE("No sigue enlaces simbólicos", "[escaner]") {
    CarpetaTemporal tmp;
    const auto real = tmp.crear("real/archivo.txt", "contenido");
    std::error_code ec;
    fs::create_directory_symlink(tmp.ruta() / "real", tmp.ruta() / "enlace-carpeta", ec);
    REQUIRE_FALSE(ec);
    fs::create_symlink(real, tmp.ruta() / "enlace-archivo.txt", ec);
    REQUIRE_FALSE(ec);

    const auto r = bd::escanear(tmp.ruta(), {});
    REQUIRE(r.archivos.size() == 1);
    CHECK(r.archivos.front().ruta == real);
}

TEST_CASE("Salta las carpetas sin permiso sin lanzar excepciones", "[escaner]") {
    CarpetaTemporal tmp;
    const auto visible = tmp.crear("visible.txt", "hola");
    tmp.crear("privada/secreto.txt", "hola");
    const auto privada = tmp.ruta() / "privada";
    fs::permissions(privada, fs::perms::none);

    // Si se ejecuta como root los permisos no aplican; la prueba sigue siendo válida
    // porque lo importante es que no lance.
    bd::ResultadoEscaneo r;
    CHECK_NOTHROW(r = bd::escanear(tmp.ruta(), {}));
    CHECK(contiene(r, visible));

    fs::permissions(privada, fs::perms::owner_all);
}
#endif
