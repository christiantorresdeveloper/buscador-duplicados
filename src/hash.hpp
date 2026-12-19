#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <span>

namespace bd {

// Valores oficiales de FNV-1a de 64 bits (http://www.isthe.com/chongo/tech/comp/fnv/).
inline constexpr std::uint64_t kFnvBase = 14695981039346656037ULL;
inline constexpr std::uint64_t kFnvPrimo = 1099511628211ULL;

// Tamaño del bloque de lectura: el archivo nunca se carga entero en memoria.
inline constexpr std::size_t kTamanoBloque = 64 * 1024;

// Continúa un hash FNV-1a con más datos. Empezar con kFnvBase.
[[nodiscard]] constexpr std::uint64_t fnv1a(std::span<const std::byte> datos,
                                            std::uint64_t hash = kFnvBase) noexcept {
    for (const std::byte b : datos) {
        hash ^= static_cast<std::uint64_t>(b);
        hash *= kFnvPrimo;  // Los enteros sin signo se desbordan de forma definida.
    }
    return hash;
}

// Hash del contenido completo de un archivo. Devuelve vacío si no se puede leer.
[[nodiscard]] std::optional<std::uint64_t> hashArchivo(const std::filesystem::path& ruta);

// Compara dos archivos byte a byte. Devuelve vacío si alguno no se puede leer.
[[nodiscard]] std::optional<bool> mismoContenido(const std::filesystem::path& a,
                                                 const std::filesystem::path& b);

}  // namespace bd
