#include "carpeta-temporal.hpp"
#include "comparador.hpp"
#include "escaner.hpp"

#include <catch2/catch_test_macros.hpp>

namespace {

bd::ResultadoComparacion analizar(const CarpetaTemporal& tmp) {
    return bd::buscarDuplicados(bd::escanear(tmp.ruta(), {}).archivos);
}

}  // namespace

TEST_CASE("Sin archivos no hay grupos", "[comparador]") {
    const auto r = bd::buscarDuplicados({});
    CHECK(r.grupos.empty());
    CHECK(r.archivosLeidos == 0);
}

TEST_CASE("Encuentra copias con distinto nombre y en distintas carpetas", "[comparador]") {
    CarpetaTemporal tmp;
    const auto a = tmp.crear("fotos/IMG_001.jpg", "misma foto");
    const auto b = tmp.crear("copia movil/foto (1).jpg", "misma foto");
    const auto c = tmp.crear("descargas/IMG_001 - copia.jpg", "misma foto");
    tmp.crear("otra.jpg", "otra foto distinta");

    const auto r = analizar(tmp);
    REQUIRE(r.grupos.size() == 1);
    const auto& grupo = r.grupos.front();
    CHECK(grupo.rutas.size() == 3);
    CHECK(grupo.tamano == 10);
    CHECK(grupo.espacioRecuperable() == 20);
    // Ordenadas: se conserva la primera alfabéticamente.
    CHECK(grupo.rutas[0] == b);
    CHECK(grupo.rutas[1] == c);
    CHECK(grupo.rutas[2] == a);
}

TEST_CASE("Mismo tamaño y distinto contenido no son duplicados", "[comparador]") {
    CarpetaTemporal tmp;
    tmp.crear("a.txt", "AAAA");
    tmp.crear("b.txt", "BBBB");
    CHECK(analizar(tmp).grupos.empty());
}

TEST_CASE("Los archivos de tamaño único no se llegan a leer", "[comparador]") {
    CarpetaTemporal tmp;
    tmp.crear("a.txt", "1");
    tmp.crear("b.txt", "22");
    tmp.crear("c.txt", "333");
    tmp.crear("d.txt", "xyz");

    const auto r = analizar(tmp);
    CHECK(r.grupos.empty());
    CHECK(r.archivosLeidos == 2);  // Solo c.txt y d.txt comparten tamaño.
}

TEST_CASE("Varios grupos se ordenan por espacio recuperable", "[comparador]") {
    CarpetaTemporal tmp;
    tmp.crear("p1.txt", "pequeno");
    tmp.crear("p2.txt", "pequeno");
    const std::string grande(5000, 'g');
    tmp.crear("g1.bin", grande);
    tmp.crear("g2.bin", grande);

    const auto r = analizar(tmp);
    REQUIRE(r.grupos.size() == 2);
    CHECK(r.grupos[0].tamano == 5000);
    CHECK(r.grupos[1].tamano == 7);
    CHECK(bd::espacioRecuperableTotal(r.grupos) == 5007);
}

TEST_CASE("Un archivo borrado entre el escaneo y la comparación se informa", "[comparador]") {
    CarpetaTemporal tmp;
    tmp.crear("a.txt", "igual");
    tmp.crear("b.txt", "igual");
    const auto c = tmp.crear("c.txt", "igual");

    const auto archivos = bd::escanear(tmp.ruta(), {}).archivos;
    std::filesystem::remove(c);

    const auto r = bd::buscarDuplicados(archivos);
    REQUIRE(r.grupos.size() == 1);
    CHECK(r.grupos.front().rutas.size() == 2);
    REQUIRE(r.ilegibles.size() == 1);
    CHECK(r.ilegibles.front() == c);
}
