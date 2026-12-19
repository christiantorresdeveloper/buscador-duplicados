#pragma once

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>

namespace bd {

// "1,5 MB", "820 B"... Usa unidades de 1024 y coma decimal.
[[nodiscard]] std::string formatearTamano(std::uintmax_t bytes);

// Acepta "500", "100KB", "1.5MB", "2 GB" (mayúsculas o minúsculas, punto o coma).
// Devuelve vacío si el texto no es válido o el número no cabe.
[[nodiscard]] std::optional<std::uintmax_t> leerTamano(std::string_view texto);

// Ruta en UTF-8, también en Windows (donde path::string() usa la página de códigos local
// y estropea tildes y eñes).
[[nodiscard]] std::string aTexto(const std::filesystem::path& ruta);

}  // namespace bd
