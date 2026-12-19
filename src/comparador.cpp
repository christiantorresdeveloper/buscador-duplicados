#include "comparador.hpp"

#include "hash.hpp"

#include <algorithm>
#include <map>
#include <unordered_map>

namespace fs = std::filesystem;

namespace bd {

namespace {

// Reparte archivos con el mismo hash en clases de contenido idéntico.
// Normalmente sale una sola clase; varias solo si hay una colisión de hash.
void separarPorContenido(std::vector<fs::path> candidatos, std::uintmax_t tamano,
                         ResultadoComparacion& resultado) {
    std::sort(candidatos.begin(), candidatos.end());

    std::vector<std::vector<fs::path>> clases;
    for (fs::path& ruta : candidatos) {
        bool colocado = false;
        bool ilegible = false;
        for (auto& clase : clases) {
            const auto iguales = mismoContenido(clase.front(), ruta);
            if (!iguales) {
                ilegible = true;
                break;
            }
            if (*iguales) {
                clase.push_back(std::move(ruta));
                colocado = true;
                break;
            }
        }
        if (ilegible) {
            resultado.ilegibles.push_back(std::move(ruta));
        } else if (!colocado) {
            clases.push_back({std::move(ruta)});
        }
    }

    for (auto& clase : clases) {
        if (clase.size() >= 2) {
            resultado.grupos.push_back({tamano, std::move(clase)});
        }
    }
}

}  // namespace

ResultadoComparacion buscarDuplicados(const std::vector<Archivo>& archivos) {
    ResultadoComparacion resultado;

    // Paso 1: por tamaño. std::map para que el orden de proceso sea estable.
    std::map<std::uintmax_t, std::vector<fs::path>> porTamano;
    for (const Archivo& archivo : archivos) {
        porTamano[archivo.tamano].push_back(archivo.ruta);
    }

    for (auto& [tamano, rutas] : porTamano) {
        if (rutas.size() < 2) {
            continue;  // Tamaño único: no puede tener duplicados, ni se abre.
        }

        // Paso 2: por hash.
        std::unordered_map<std::uint64_t, std::vector<fs::path>> porHash;
        for (fs::path& ruta : rutas) {
            ++resultado.archivosLeidos;
            if (const auto hash = hashArchivo(ruta)) {
                porHash[*hash].push_back(std::move(ruta));
            } else {
                resultado.ilegibles.push_back(std::move(ruta));
            }
        }

        // Paso 3: byte a byte.
        for (auto& [hash, candidatos] : porHash) {
            if (candidatos.size() >= 2) {
                separarPorContenido(std::move(candidatos), tamano, resultado);
            }
        }
    }

    std::sort(resultado.grupos.begin(), resultado.grupos.end(),
              [](const GrupoDuplicados& a, const GrupoDuplicados& b) {
                  if (a.espacioRecuperable() != b.espacioRecuperable()) {
                      return a.espacioRecuperable() > b.espacioRecuperable();
                  }
                  return a.rutas.front() < b.rutas.front();
              });
    std::sort(resultado.ilegibles.begin(), resultado.ilegibles.end());
    return resultado;
}

std::uintmax_t espacioRecuperableTotal(const std::vector<GrupoDuplicados>& grupos) noexcept {
    std::uintmax_t total = 0;
    for (const auto& grupo : grupos) {
        total += grupo.espacioRecuperable();
    }
    return total;
}

}  // namespace bd
