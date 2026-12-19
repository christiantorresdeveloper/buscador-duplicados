#pragma once

#include "comparador.hpp"

#include <filesystem>
#include <ostream>
#include <string>
#include <string_view>

namespace bd {

// Informe legible para la consola.
void imprimirInforme(std::ostream& salida, const ResultadoComparacion& resultado,
                     std::size_t archivosEscaneados);

// Una fila por archivo duplicado: grupo;tamaño;accion;ruta (separador ';' para Excel en español).
void escribirCsv(std::ostream& salida, const std::vector<GrupoDuplicados>& grupos);

// Entrecomilla un campo CSV si contiene separador, comillas o saltos de línea.
[[nodiscard]] std::string campoCsv(std::string_view valor);

}  // namespace bd
