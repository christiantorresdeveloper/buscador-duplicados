#pragma once

#include "comparador.hpp"

#include <filesystem>
#include <string>
#include <vector>

namespace bd {

struct Movimiento {
    std::filesystem::path origen;
    std::filesystem::path destino;
};

struct ErrorMovimiento {
    std::filesystem::path origen;
    std::string motivo;
};

struct ResultadoCuarentena {
    std::vector<Movimiento> movidos;
    std::vector<ErrorMovimiento> errores;
};

// Mueve a `carpeta` todas las copias de cada grupo menos la primera.
// Nunca borra nada. Si `simular` es true solo calcula qué haría.
// Si ya existe un archivo con el mismo nombre en destino, añade " (2)", " (3)"...
[[nodiscard]] ResultadoCuarentena moverACuarentena(const std::vector<GrupoDuplicados>& grupos,
                                                   const std::filesystem::path& carpeta,
                                                   bool simular);

}  // namespace bd
