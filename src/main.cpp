#include "argumentos.hpp"
#include "comparador.hpp"
#include "cuarentena.hpp"
#include "escaner.hpp"
#include "informe.hpp"
#include "tamanos.hpp"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <shellapi.h>
#endif

namespace fs = std::filesystem;

namespace {

// En Windows, argv usa la página de códigos local y pierde caracteres como la ñ o el €.
// Se leen los argumentos en UTF-16 y se guardan como rutas, que no pierden nada.
std::vector<fs::path> argumentosDelPrograma([[maybe_unused]] int argc, [[maybe_unused]] char** argv) {
    std::vector<fs::path> args;
#ifdef _WIN32
    int total = 0;
    wchar_t** anchos = CommandLineToArgvW(GetCommandLineW(), &total);
    if (anchos != nullptr) {
        for (int i = 1; i < total; ++i) {
            args.emplace_back(anchos[i]);
        }
        LocalFree(anchos);
    }
    // La consola de Windows mostrará correctamente el texto UTF-8 que escribimos.
    SetConsoleOutputCP(CP_UTF8);
#else
    for (int i = 1; i < argc; ++i) {
        args.emplace_back(argv[i]);
    }
#endif
    return args;
}

int ejecutar(const bd::Argumentos& args) {
    std::error_code ec;
    if (!fs::is_directory(args.carpeta, ec)) {
        std::cerr << "Error: no existe la carpeta " << bd::aTexto(args.carpeta) << '\n';
        return 2;
    }

    const auto inicio = std::chrono::steady_clock::now();

    std::cout << "Analizando " << bd::aTexto(args.carpeta) << "...\n";
    const bd::ResultadoEscaneo escaneo = bd::escanear(args.carpeta, args.escaneo);
    const bd::ResultadoComparacion comparacion = bd::buscarDuplicados(escaneo.archivos);

    bd::imprimirInforme(std::cout, comparacion, escaneo.archivos.size());
    if (!escaneo.inaccesibles.empty()) {
        std::cout << "\nCarpetas o archivos sin acceso (omitidos): " << escaneo.inaccesibles.size()
                  << '\n';
    }

    const auto duracion = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - inicio);
    std::cout << "Tiempo: " << duracion.count() << " ms\n";

    int codigo = 0;

    if (args.csv) {
        std::ofstream csv(*args.csv, std::ios::binary);
        if (!csv) {
            std::cerr << "Error: no se puede escribir " << bd::aTexto(*args.csv) << '\n';
            codigo = 1;
        } else {
            bd::escribirCsv(csv, comparacion.grupos);
            std::cout << "Informe CSV guardado en " << bd::aTexto(*args.csv) << '\n';
        }
    }

    if (args.cuarentena) {
        const auto resultado = bd::moverACuarentena(comparacion.grupos, *args.cuarentena, args.simular);
        std::cout << '\n' << (args.simular ? "Simulación (no se ha movido nada):\n" : "Cuarentena:\n");
        for (const auto& movimiento : resultado.movidos) {
            std::cout << "  " << bd::aTexto(movimiento.origen) << "  ->  "
                      << bd::aTexto(movimiento.destino) << '\n';
        }
        for (const auto& error : resultado.errores) {
            std::cerr << "  Error con " << bd::aTexto(error.origen) << ": " << error.motivo << '\n';
        }
        std::cout << (args.simular ? "Se moverían " : "Movidos ") << resultado.movidos.size()
                  << " archivos.\n";
        if (!resultado.errores.empty()) {
            codigo = 1;
        }
    }

    return codigo;
}

}  // namespace

int main(int argc, char** argv) {
    try {
        const auto leido = bd::leerArgumentos(argumentosDelPrograma(argc, argv));
        if (!leido.argumentos) {
            std::cerr << "Error: " << leido.error << "\n\n" << bd::textoAyuda();
            return 2;
        }
        const bd::Argumentos& args = *leido.argumentos;
        if (args.ayuda) {
            std::cout << bd::textoAyuda();
            return 0;
        }
        if (args.version) {
            std::cout << "buscador-duplicados 1.0.0\n";
            return 0;
        }
        return ejecutar(args);
    } catch (const std::exception& e) {
        // Último recurso: memoria agotada u otro error inesperado.
        std::cerr << "Error inesperado: " << e.what() << '\n';
        return 3;
    }
}
