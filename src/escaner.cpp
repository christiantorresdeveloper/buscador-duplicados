#include "escaner.hpp"

#include <algorithm>
#include <system_error>

namespace fs = std::filesystem;

namespace bd {

namespace {

bool estaExcluida(const fs::path& carpeta, const std::vector<fs::path>& excluidas) {
    const fs::path nombre = carpeta.filename();
    return std::find(excluidas.begin(), excluidas.end(), nombre) != excluidas.end();
}

}  // namespace

ResultadoEscaneo escanear(const fs::path& raiz, const OpcionesEscaneo& opciones) {
    ResultadoEscaneo resultado;

    std::error_code ec;
    fs::recursive_directory_iterator it(raiz, fs::directory_options::skip_permission_denied, ec);
    if (ec) {
        resultado.inaccesibles.push_back(raiz);
        return resultado;
    }

    const fs::recursive_directory_iterator fin;
    fs::path anterior = raiz;
    bool primeraVuelta = true;
    while (true) {
        if (!primeraVuelta) {
            // increment(ec) en lugar de ++it para que un error no lance una excepción.
            it.increment(ec);
            if (ec) {
                // Tras un error el iterador puede quedar en el final: no se puede usar *it.
                resultado.inaccesibles.push_back(anterior);
                ec.clear();
            }
        }
        primeraVuelta = false;
        if (it == fin) {
            break;
        }

        const fs::directory_entry& entrada = *it;
        anterior = entrada.path();

        std::error_code ecEntrada;
        if (entrada.is_symlink(ecEntrada)) {
            continue;  // Ni archivos ni carpetas enlazadas.
        }
        if (entrada.is_directory(ecEntrada)) {
            if (estaExcluida(entrada.path(), opciones.carpetasExcluidas)) {
                it.disable_recursion_pending();
            }
            continue;
        }
        if (!entrada.is_regular_file(ecEntrada)) {
            continue;  // Dispositivos, tuberías, sockets...
        }

        const std::uintmax_t tamano = entrada.file_size(ecEntrada);
        if (ecEntrada) {
            resultado.inaccesibles.push_back(entrada.path());
            continue;
        }
        if (tamano >= opciones.tamanoMinimo) {
            resultado.archivos.push_back({entrada.path(), tamano});
        }
    }

    return resultado;
}

}  // namespace bd
