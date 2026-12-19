#pragma once

#include <atomic>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <string>
#include <string_view>

// Carpeta temporal que se borra sola al salir del ámbito (RAII).
class CarpetaTemporal {
public:
    CarpetaTemporal() {
        static std::atomic<int> contador{0};
        const auto marca = std::chrono::steady_clock::now().time_since_epoch().count();
        ruta_ = std::filesystem::temp_directory_path() /
                ("bd-prueba-" + std::to_string(marca) + "-" + std::to_string(contador++));
        std::filesystem::create_directories(ruta_);
    }

    ~CarpetaTemporal() {
        std::error_code ec;
        std::filesystem::remove_all(ruta_, ec);
    }

    CarpetaTemporal(const CarpetaTemporal&) = delete;
    CarpetaTemporal& operator=(const CarpetaTemporal&) = delete;

    [[nodiscard]] const std::filesystem::path& ruta() const noexcept { return ruta_; }

    // Crea un archivo (y sus carpetas) con el contenido indicado.
    std::filesystem::path crear(const std::filesystem::path& relativa, std::string_view contenido) const {
        const auto completa = ruta_ / relativa;
        std::filesystem::create_directories(completa.parent_path());
        std::ofstream salida(completa, std::ios::binary);
        salida.write(contenido.data(), static_cast<std::streamsize>(contenido.size()));
        return completa;
    }

private:
    std::filesystem::path ruta_;
};

// Para escribir rutas con tildes de forma portable: u8"..." -> path.
inline std::filesystem::path u8ruta(std::u8string_view texto) {
    return std::filesystem::path(texto);
}
