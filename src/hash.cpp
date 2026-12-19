#include "hash.hpp"

#include <algorithm>
#include <fstream>
#include <vector>

namespace bd {

namespace {

// Lee hasta buffer.size() bytes y devuelve cuántos se han leído realmente.
std::size_t leerBloque(std::ifstream& entrada, std::vector<char>& buffer) {
    entrada.read(buffer.data(), static_cast<std::streamsize>(buffer.size()));
    return static_cast<std::size_t>(entrada.gcount());
}

}  // namespace

std::optional<std::uint64_t> hashArchivo(const std::filesystem::path& ruta) {
    std::ifstream entrada(ruta, std::ios::binary);
    if (!entrada) {
        return std::nullopt;
    }

    std::vector<char> buffer(kTamanoBloque);
    std::uint64_t hash = kFnvBase;
    while (true) {
        const std::size_t leidos = leerBloque(entrada, buffer);
        if (leidos == 0) {
            break;
        }
        hash = fnv1a(std::as_bytes(std::span(buffer.data(), leidos)), hash);
    }

    // eof es el final normal; bad indica un error de lectura real.
    if (entrada.bad()) {
        return std::nullopt;
    }
    return hash;
}

std::optional<bool> mismoContenido(const std::filesystem::path& a, const std::filesystem::path& b) {
    std::ifstream entradaA(a, std::ios::binary);
    std::ifstream entradaB(b, std::ios::binary);
    if (!entradaA || !entradaB) {
        return std::nullopt;
    }

    std::vector<char> bufferA(kTamanoBloque);
    std::vector<char> bufferB(kTamanoBloque);
    while (true) {
        const std::size_t leidosA = leerBloque(entradaA, bufferA);
        const std::size_t leidosB = leerBloque(entradaB, bufferB);
        if (entradaA.bad() || entradaB.bad()) {
            return std::nullopt;
        }
        if (leidosA != leidosB) {
            return false;
        }
        if (leidosA == 0) {
            return true;
        }
        if (!std::equal(bufferA.begin(), bufferA.begin() + static_cast<std::ptrdiff_t>(leidosA),
                        bufferB.begin())) {
            return false;
        }
    }
}

}  // namespace bd
