#pragma once

#include "escaner.hpp"

#include <cstdint>
#include <filesystem>
#include <vector>

namespace bd {

struct GrupoDuplicados {
    std::uintmax_t tamano = 0;
    // Ordenadas alfabéticamente: la primera es la que se conserva.
    std::vector<std::filesystem::path> rutas;

    // Bytes que se liberan conservando una sola copia.
    [[nodiscard]] std::uintmax_t espacioRecuperable() const noexcept {
        return rutas.size() < 2 ? 0 : tamano * (rutas.size() - 1);
    }
};

struct ResultadoComparacion {
    std::vector<GrupoDuplicados> grupos;
    std::vector<std::filesystem::path> ilegibles;
    // Cuántos archivos se llegaron a leer (los de tamaño único no se leen nunca).
    std::size_t archivosLeidos = 0;
};

// Busca archivos con exactamente el mismo contenido en tres pasos:
//   1. Agrupar por tamaño (sin leer nada).
//   2. Dentro de cada tamaño, agrupar por hash FNV-1a.
//   3. Confirmar byte a byte para descartar colisiones de hash.
// Los grupos salen ordenados de mayor a menor espacio recuperable.
[[nodiscard]] ResultadoComparacion buscarDuplicados(const std::vector<Archivo>& archivos);

[[nodiscard]] std::uintmax_t espacioRecuperableTotal(const std::vector<GrupoDuplicados>& grupos) noexcept;

}  // namespace bd
