#pragma once

#include "escaner.hpp"

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace bd {

struct Argumentos {
    std::filesystem::path carpeta;
    OpcionesEscaneo escaneo;
    std::optional<std::filesystem::path> csv;
    std::optional<std::filesystem::path> cuarentena;
    bool simular = false;
    bool ayuda = false;
    bool version = false;
};

struct ResultadoArgumentos {
    std::optional<Argumentos> argumentos;
    std::string error;  // Vacío si todo ha ido bien.
};

// Recibe los argumentos sin el nombre del programa. Se usan rutas (y no std::string)
// para no perder caracteres no ASCII en Windows.
[[nodiscard]] ResultadoArgumentos leerArgumentos(const std::vector<std::filesystem::path>& args);

[[nodiscard]] std::string textoAyuda();

}  // namespace bd
