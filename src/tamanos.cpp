#include "tamanos.hpp"

#include <array>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <limits>

namespace bd {

std::string formatearTamano(std::uintmax_t bytes) {
    static constexpr std::array<const char*, 5> unidades{"B", "KB", "MB", "GB", "TB"};

    if (bytes < 1024) {
        return std::to_string(bytes) + " B";
    }

    auto valor = static_cast<double>(bytes);
    std::size_t unidad = 0;
    while (valor >= 1024.0 && unidad + 1 < unidades.size()) {
        valor /= 1024.0;
        ++unidad;
    }

    std::array<char, 32> texto{};
    std::snprintf(texto.data(), texto.size(), "%.1f %s", valor, unidades[unidad]);
    std::string resultado = texto.data();
    for (char& c : resultado) {
        if (c == '.') {
            c = ',';
        }
    }
    return resultado;
}

std::optional<std::uintmax_t> leerTamano(std::string_view texto) {
    std::size_t i = 0;
    double entero = 0.0;
    double decimales = 0.0;
    double divisor = 1.0;
    bool hayDigitos = false;
    bool enDecimales = false;

    for (; i < texto.size(); ++i) {
        const char c = texto[i];
        if (std::isdigit(static_cast<unsigned char>(c)) != 0) {
            hayDigitos = true;
            const double digito = c - '0';
            if (enDecimales) {
                divisor *= 10.0;
                decimales += digito / divisor;
            } else {
                entero = entero * 10.0 + digito;
            }
        } else if ((c == '.' || c == ',') && !enDecimales) {
            enDecimales = true;
        } else {
            break;
        }
    }
    if (!hayDigitos) {
        return std::nullopt;
    }

    while (i < texto.size() && texto[i] == ' ') {
        ++i;
    }

    std::string sufijo;
    for (; i < texto.size(); ++i) {
        sufijo += static_cast<char>(std::toupper(static_cast<unsigned char>(texto[i])));
    }

    double multiplicador = 1.0;
    if (sufijo.empty() || sufijo == "B") {
        multiplicador = 1.0;
    } else if (sufijo == "K" || sufijo == "KB") {
        multiplicador = 1024.0;
    } else if (sufijo == "M" || sufijo == "MB") {
        multiplicador = 1024.0 * 1024.0;
    } else if (sufijo == "G" || sufijo == "GB") {
        multiplicador = 1024.0 * 1024.0 * 1024.0;
    } else {
        return std::nullopt;
    }

    const double bytes = std::floor((entero + decimales) * multiplicador);
    // Convertir un double fuera de rango a entero es comportamiento indefinido: se comprueba antes.
    if (!(bytes < static_cast<double>(std::numeric_limits<std::uintmax_t>::max()))) {
        return std::nullopt;
    }
    return static_cast<std::uintmax_t>(bytes);
}

std::string aTexto(const std::filesystem::path& ruta) {
    const std::u8string utf8 = ruta.u8string();
    return {utf8.begin(), utf8.end()};
}

}  // namespace bd
