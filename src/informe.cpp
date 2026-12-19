#include "informe.hpp"

#include "tamanos.hpp"

namespace bd {

void imprimirInforme(std::ostream& salida, const ResultadoComparacion& resultado,
                     std::size_t archivosEscaneados) {
    const auto& grupos = resultado.grupos;

    std::size_t sobrantes = 0;
    for (const auto& grupo : grupos) {
        sobrantes += grupo.rutas.size() - 1;
    }

    salida << "Archivos analizados: " << archivosEscaneados << " (leídos: "
           << resultado.archivosLeidos << ")\n";

    if (grupos.empty()) {
        salida << "No se han encontrado duplicados.\n";
    } else {
        std::size_t numero = 1;
        for (const auto& grupo : grupos) {
            salida << "\nGrupo " << numero++ << ": " << grupo.rutas.size() << " copias de "
                   << formatearTamano(grupo.tamano) << " (se liberan "
                   << formatearTamano(grupo.espacioRecuperable()) << ")\n";
            bool primera = true;
            for (const auto& ruta : grupo.rutas) {
                salida << (primera ? "  [conservar] " : "  [duplicado] ") << aTexto(ruta) << '\n';
                primera = false;
            }
        }
        salida << "\nResumen: " << grupos.size() << " grupos, " << sobrantes
               << " archivos sobrantes, " << formatearTamano(espacioRecuperableTotal(grupos))
               << " recuperables.\n";
    }

    if (!resultado.ilegibles.empty()) {
        salida << "\nNo se han podido leer " << resultado.ilegibles.size() << " archivos:\n";
        for (const auto& ruta : resultado.ilegibles) {
            salida << "  " << aTexto(ruta) << '\n';
        }
    }
}

std::string campoCsv(std::string_view valor) {
    if (valor.find_first_of(";\"\r\n") == std::string_view::npos) {
        return std::string(valor);
    }
    std::string resultado = "\"";
    for (const char c : valor) {
        if (c == '"') {
            resultado += '"';
        }
        resultado += c;
    }
    resultado += '"';
    return resultado;
}

void escribirCsv(std::ostream& salida, const std::vector<GrupoDuplicados>& grupos) {
    salida << "\xEF\xBB\xBF";  // BOM UTF-8: Excel abre bien las tildes.
    salida << "grupo;tamano_bytes;accion;ruta\r\n";
    std::size_t numero = 1;
    for (const auto& grupo : grupos) {
        bool primera = true;
        for (const auto& ruta : grupo.rutas) {
            salida << numero << ';' << grupo.tamano << ';'
                   << (primera ? "conservar" : "duplicado") << ';' << campoCsv(aTexto(ruta))
                   << "\r\n";
            primera = false;
        }
        ++numero;
    }
}

}  // namespace bd
