#include "argumentos.hpp"
#include "carpeta-temporal.hpp"

#include <catch2/catch_test_macros.hpp>

namespace fs = std::filesystem;

namespace {

bd::ResultadoArgumentos leer(std::initializer_list<const char*> args) {
    std::vector<fs::path> rutas;
    for (const char* a : args) {
        rutas.emplace_back(a);
    }
    return bd::leerArgumentos(rutas);
}

}  // namespace

TEST_CASE("Lee la carpeta y todas las opciones", "[argumentos]") {
    const auto r = leer({"fotos", "--min-tamano", "100KB", "--excluir", ".git", "--excluir",
                         "node_modules", "--csv", "informe.csv", "--mover", "cuarentena", "--simular"});
    REQUIRE(r.argumentos.has_value());
    const auto& a = *r.argumentos;
    CHECK(a.carpeta == "fotos");
    CHECK(a.escaneo.tamanoMinimo == 102400);
    CHECK(a.escaneo.carpetasExcluidas.size() == 2);
    CHECK(a.csv == fs::path("informe.csv"));
    CHECK(a.cuarentena == fs::path("cuarentena"));
    CHECK(a.simular);
}

TEST_CASE("Acepta carpetas con tildes y espacios", "[argumentos]") {
    const auto r = bd::leerArgumentos({u8ruta(u8"Mis imágenes de España")});
    REQUIRE(r.argumentos.has_value());
    CHECK(r.argumentos->carpeta == u8ruta(u8"Mis imágenes de España"));
}

TEST_CASE("La ayuda no necesita carpeta", "[argumentos]") {
    const auto r = leer({"--ayuda"});
    REQUIRE(r.argumentos.has_value());
    CHECK(r.argumentos->ayuda);
}

TEST_CASE("Errores de uso con mensaje claro", "[argumentos]") {
    CHECK(leer({}).error == "falta la carpeta que se quiere analizar");
    CHECK(leer({"a", "b"}).error == "solo se puede indicar una carpeta");
    CHECK(leer({"a", "--csv"}).error == "--csv necesita la ruta del archivo de salida");
    CHECK(leer({"a", "--min-tamano", "mucho"}).error == "tamaño no válido: mucho");
    CHECK(leer({"a", "--borrar"}).error == "opción desconocida: --borrar");
    CHECK(leer({"a", "--simular"}).error == "--simular solo tiene sentido junto a --mover");
}
