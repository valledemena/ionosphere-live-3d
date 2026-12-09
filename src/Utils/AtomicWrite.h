#pragma once
// Escritura atomica de ficheros compartida por las caches de datos (IMP-3).
//
// Patron (el mismo que ya usan FetchState y TecCache):
// - tmp UNICO por escritura: dos escritores concurrentes no comparten .tmp
//   (compartirlo entrelaza los bytes y pierde el rename).
// - reemplazo portable: rename (POSIX reemplaza) y MoveFileExW en Windows
//   (rename NO reemplaza alli; sin esto la segunda escritura falla y la cache
//   deja de actualizarse).
// - si algo falla se limpia el tmp: nunca se deja basura a medias.
//
// Solo std (+windows.h bajo _WIN32). Sin estado global salvo el contador de tmp.
#include <atomic>
#include <cstdio>
#include <filesystem>
#include <string>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

namespace atomicwrite {

// Nombre temporal hermano del destino (mismo directorio: el rename no cruza
// volumen) y unico dentro del proceso.
inline std::filesystem::path uniqueTmp(const std::filesystem::path& dst) {
    static std::atomic<unsigned> seq{0};
    std::filesystem::path tmp = dst;
    tmp += ".tmp" + std::to_string(seq.fetch_add(1, std::memory_order_relaxed));
    return tmp;
}

// Reemplaza dst con tmp. true si el destino quedo con el contenido del tmp.
inline bool replaceFile(const std::filesystem::path& tmp,
                        const std::filesystem::path& dst) {
    std::error_code ec;
    std::filesystem::rename(tmp, dst, ec);
    if (!ec) return true;
#ifdef _WIN32
    if (::MoveFileExW(tmp.wstring().c_str(), dst.wstring().c_str(),
                      MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
        return true;
#endif
    {
        // Ultimo recurso: borrar destino y reintentar (ventana no atomica).
        std::filesystem::remove(dst, ec);
        ec.clear();
        std::filesystem::rename(tmp, dst, ec);
    }
    if (ec) {
        std::error_code e2;
        std::filesystem::remove(tmp, e2);
        return false;
    }
    return true;
}

// Escribe size bytes de data en dst de forma atomica (crea directorios padre).
inline bool writeBytes(const std::filesystem::path& dst, const void* data,
                       std::size_t size) {
    namespace fs = std::filesystem;
    std::error_code ec;
    if (dst.has_parent_path()) fs::create_directories(dst.parent_path(), ec);
    if (ec) return false;
    const fs::path tmp = uniqueTmp(dst);
    FILE* fp = std::fopen(tmp.string().c_str(), "wb");
    if (!fp) return false;
    bool ok = size == 0 || std::fwrite(data, 1, size, fp) == size;
    if (std::fclose(fp) != 0) ok = false;
    if (!ok) {
        fs::remove(tmp, ec);
        return false;
    }
    return replaceFile(tmp, dst);
}

}  // namespace atomicwrite
