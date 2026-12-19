#include "argumentos.hpp"

#include "tamanos.hpp"

namespace fs = std::filesystem;

namespace bd {

namespace {

ResultadoArgumentos fallo(std::string mensaje) {
    return {std::nullopt, std::move(mensaje)};
}

}  // namespace

ResultadoArgumentos leerArgumentos(const std::vector<fs::path>& args) {
    Argumentos resultado;
    bool hayCarpeta = false;

    for (std::size_t i = 0; i < args.size(); ++i) {
        const std::string actual = aTexto(args[i]);

        // Opciones que necesitan un valor a continuación.
        auto siguiente = [&]() -> const fs::path* {
            if (i + 1 >= args.size()) {
                return nullptr;
            }
            return &args[++i];
        };

        if (actual == "-h" || actual == "--ayuda") {
            resultado.ayuda = true;
        } else if (actual == "--version") {
            resultado.version = true;
        } else if (actual == "--simular") {
            resultado.simular = true;
        } else if (actual == "--csv") {
            const fs::path* valor = siguiente();
            if (valor == nullptr) {
                return fallo("--csv necesita la ruta del archivo de salida");
            }
            resultado.csv = *valor;
        } else if (actual == "--mover") {
            const fs::path* valor = siguiente();
            if (valor == nullptr) {
                return fallo("--mover necesita la carpeta de cuarentena");
            }
            resultado.cuarentena = *valor;
        } else if (actual == "--min-tamano") {
            const fs::path* valor = siguiente();
            if (valor == nullptr) {
                return fallo("--min-tamano necesita un tamaño, por ejemplo 100KB");
            }
            const auto tamano = leerTamano(aTexto(*valor));
            if (!tamano) {
                return fallo("tamaño no válido: " + aTexto(*valor));
            }
            resultado.escaneo.tamanoMinimo = *tamano == 0 ? 1 : *tamano;
        } else if (actual == "--excluir") {
            const fs::path* valor = siguiente();
            if (valor == nullptr) {
                return fallo("--excluir necesita el nombre de una carpeta");
            }
            resultado.escaneo.carpetasExcluidas.push_back(*valor);
        } else if (actual.starts_with("-")) {
            return fallo("opción desconocida: " + actual);
        } else if (hayCarpeta) {
            return fallo("solo se puede indicar una carpeta");
        } else {
            resultado.carpeta = args[i];
            hayCarpeta = true;
        }
    }

    if (!hayCarpeta && !resultado.ayuda && !resultado.version) {
        return fallo("falta la carpeta que se quiere analizar");
    }
    if (resultado.simular && !resultado.cuarentena) {
        return fallo("--simular solo tiene sentido junto a --mover");
    }
    return {resultado, {}};
}

std::string textoAyuda() {
    return R"(Uso: buscador-duplicados CARPETA [opciones]

Busca archivos con contenido idéntico (aunque tengan distinto nombre) y
calcula cuánto espacio se puede liberar. Nunca borra nada.

Opciones:
  --min-tamano TAMAÑO   Ignora archivos más pequeños (ej. 100KB, 1,5MB). Por defecto 1 B.
  --excluir NOMBRE      No entra en carpetas con ese nombre. Se puede repetir.
  --csv ARCHIVO         Guarda el informe en CSV (separado por ';', se abre en Excel).
  --mover CARPETA       Mueve las copias sobrantes a una carpeta de cuarentena.
  --simular             Con --mover: muestra qué se movería sin tocar nada.
  --version             Muestra la versión.
  -h, --ayuda           Muestra esta ayuda.

Ejemplo:
  buscador-duplicados "C:\Users\yo\Fotos" --min-tamano 100KB --excluir .git --csv informe.csv
)";
}

}  // namespace bd
