#include "cuarentena.hpp"

#include <set>
#include <system_error>

namespace fs = std::filesystem;

namespace bd {

namespace {

// Busca un nombre libre en la carpeta, teniendo en cuenta también los ya reservados
// en esta misma ejecución (necesario en modo simulación, donde no se crea nada).
fs::path nombreLibre(const fs::path& carpeta, const fs::path& nombre, std::set<fs::path>& reservados) {
    fs::path candidato = carpeta / nombre;
    std::error_code ec;
    for (int n = 2; fs::exists(candidato, ec) || reservados.contains(candidato); ++n) {
        fs::path otro = nombre.stem();
        otro += " (" + std::to_string(n) + ")";
        otro += nombre.extension();
        candidato = carpeta / otro;
    }
    reservados.insert(candidato);
    return candidato;
}

// rename falla entre discos distintos; en ese caso se copia y después se borra el original.
std::error_code mover(const fs::path& origen, const fs::path& destino) {
    std::error_code ec;
    fs::rename(origen, destino, ec);
    if (!ec) {
        return {};
    }
    ec.clear();
    fs::copy_file(origen, destino, fs::copy_options::none, ec);
    if (ec) {
        return ec;
    }
    fs::remove(origen, ec);
    return ec;
}

}  // namespace

ResultadoCuarentena moverACuarentena(const std::vector<GrupoDuplicados>& grupos,
                                     const fs::path& carpeta, bool simular) {
    ResultadoCuarentena resultado;

    if (!simular) {
        std::error_code ec;
        fs::create_directories(carpeta, ec);
        if (ec) {
            for (const auto& grupo : grupos) {
                for (std::size_t i = 1; i < grupo.rutas.size(); ++i) {
                    resultado.errores.push_back({grupo.rutas[i], "no se puede crear la carpeta de cuarentena"});
                }
            }
            return resultado;
        }
    }

    std::set<fs::path> reservados;
    for (const auto& grupo : grupos) {
        for (std::size_t i = 1; i < grupo.rutas.size(); ++i) {
            const fs::path& origen = grupo.rutas[i];
            const fs::path destino = nombreLibre(carpeta, origen.filename(), reservados);
            if (simular) {
                resultado.movidos.push_back({origen, destino});
                continue;
            }
            if (const std::error_code ec = mover(origen, destino)) {
                resultado.errores.push_back({origen, ec.message()});
            } else {
                resultado.movidos.push_back({origen, destino});
            }
        }
    }
    return resultado;
}

}  // namespace bd
