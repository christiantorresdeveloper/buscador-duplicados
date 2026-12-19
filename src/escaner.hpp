#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace bd {

struct OpcionesEscaneo {
    // Los archivos más pequeños se ignoran. Por defecto 1: los archivos vacíos no cuentan.
    std::uintmax_t tamanoMinimo = 1;
    // Nombres de carpeta que no se recorren (por ejemplo ".git" o "node_modules").
    std::vector<std::filesystem::path> carpetasExcluidas;
};

struct Archivo {
    std::filesystem::path ruta;
    std::uintmax_t tamano = 0;
};

struct ResultadoEscaneo {
    std::vector<Archivo> archivos;
    // Rutas que no se han podido leer (sin permiso, borradas durante el escaneo...).
    std::vector<std::filesystem::path> inaccesibles;
};

// Recorre la carpeta de forma recursiva. No lanza excepciones por carpetas sin permiso
// y no sigue enlaces simbólicos, para no contar el mismo archivo dos veces.
[[nodiscard]] ResultadoEscaneo escanear(const std::filesystem::path& raiz,
                                        const OpcionesEscaneo& opciones);

}  // namespace bd
