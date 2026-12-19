#include "carpeta-temporal.hpp"
#include "hash.hpp"

#include <catch2/catch_test_macros.hpp>

#include <string>

namespace {

std::uint64_t hashTexto(std::string_view texto) {
    return bd::fnv1a(std::as_bytes(std::span(texto.data(), texto.size())));
}

}  // namespace

TEST_CASE("FNV-1a coincide con los valores de referencia", "[hash]") {
    // Vectores de prueba oficiales de FNV-1a de 64 bits.
    CHECK(hashTexto("") == 0xcbf29ce484222325ULL);
    CHECK(hashTexto("a") == 0xaf63dc4c8601ec8cULL);
    CHECK(hashTexto("foobar") == 0x85944171f73967e8ULL);
}

TEST_CASE("FNV-1a se puede calcular por partes", "[hash]") {
    const std::string texto = "hola mundo";
    const auto mitad1 = hashTexto(std::string_view(texto).substr(0, 4));
    const auto completo = bd::fnv1a(std::as_bytes(std::span(texto.data() + 4, texto.size() - 4)), mitad1);
    CHECK(completo == hashTexto(texto));
}

TEST_CASE("El hash de un archivo es el de su contenido, aunque supere un bloque", "[hash]") {
    CarpetaTemporal tmp;
    const std::string grande(bd::kTamanoBloque * 3 + 17, 'x');
    const auto ruta = tmp.crear("grande.bin", grande);

    const auto hash = bd::hashArchivo(ruta);
    REQUIRE(hash.has_value());
    CHECK(*hash == hashTexto(grande));
}

TEST_CASE("Un archivo que no existe no tiene hash", "[hash]") {
    CarpetaTemporal tmp;
    CHECK_FALSE(bd::hashArchivo(tmp.ruta() / "no-existe.txt").has_value());
}

TEST_CASE("Comparación byte a byte", "[hash]") {
    CarpetaTemporal tmp;
    const std::string base(bd::kTamanoBloque + 10, 'a');
    std::string distintoAlFinal = base;
    distintoAlFinal.back() = 'b';

    const auto a = tmp.crear("a.bin", base);
    const auto b = tmp.crear("b.bin", base);
    const auto c = tmp.crear("c.bin", distintoAlFinal);
    const auto d = tmp.crear("d.bin", base + "extra");

    CHECK(bd::mismoContenido(a, b) == true);
    CHECK(bd::mismoContenido(a, c) == false);
    CHECK(bd::mismoContenido(a, d) == false);
    CHECK_FALSE(bd::mismoContenido(a, tmp.ruta() / "no-existe").has_value());
}
