#pragma once
// =============================================================================
// SettingsStore: persistencia de settings.cfg con escritura atomica y lectura
// sin truncamiento. Header solo, std puro: testeable sin App, GL ni red.
// =============================================================================
#include <algorithm>
#include <cerrno>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <limits>
#include <string>
#include <cstdlib>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace settings {

// Unica fuente de la ruta: absoluta resuelta desde el CWD del proceso.
// Esto NO elimina la dependencia del directorio de trabajo, la hace
// explicita y consistente entre lectura y escritura.
inline std::string settingsPath() {
    return std::filesystem::absolute(std::filesystem::path("settings.cfg")).string();
}

// failAt == SIZE_MAX -> escritura normal. En otro caso, escribe exactamente
// min(failAt, content.size()) bytes en .tmp y retorna false SIN promover.
// En errores reales de E/S se elimina .tmp; en el modo inyectado se conserva
// a proposito para que el test compruebe que no hubo promocion.
inline bool atomicWriteText(const std::string& path, const std::string& content,
                            std::size_t failAt = SIZE_MAX) {
    const std::string tmp = path + ".tmp";
    FILE* f = std::fopen(tmp.c_str(), "wb");
    if (!f) return false;
    const std::size_t n = (failAt == SIZE_MAX)
                              ? content.size()
                              : (std::min)(failAt, content.size());
    bool ok = (std::fwrite(content.data(), 1, n, f) == n);
    if (std::fclose(f) != 0) ok = false;
    if (failAt != SIZE_MAX || !ok) {
        if (failAt == SIZE_MAX) std::remove(tmp.c_str());
        return false;
    }
#ifdef _WIN32
    if (!::MoveFileExA(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING)) {
        std::remove(tmp.c_str());
        return false;
    }
#else
    if (std::rename(tmp.c_str(), path.c_str()) != 0) {
        std::remove(tmp.c_str());
        return false;
    }
#endif
    return true;
}

// M-10b: numero ESTRICTO (consumo completo, finito, sin ERANGE). false = se
// ignora el valor (el llamador avisa): nunca se acepta "1.5junk", inf ni nan.
inline bool parseNumber(const std::string& text, double& out) {
    std::size_t i = 0, j = text.size();
    while (i < j && (text[i] == ' ' || text[i] == '\t' || text[i] == '\r')) ++i;
    while (j > i && (text[j - 1] == ' ' || text[j - 1] == '\t' || text[j - 1] == '\r')) --j;
    if (i == j) return false;
    const std::string s = text.substr(i, j - i);
    errno = 0;
    char* end = nullptr;
    const double v = std::strtod(s.c_str(), &end);
    if (end == s.c_str() || *end != '\0') return false;
    if (errno == ERANGE || !std::isfinite(v)) return false;
    out = v;
    return true;
}

// Lector de lineas completas: getline no trunca rutas largas.
inline std::vector<std::string> readAllLines(const std::string& path) {
    std::vector<std::string> lines;
    std::ifstream f(path);
    if (!f) return lines;
    std::string line;
    while (std::getline(f, line)) lines.push_back(line);
    return lines;
}

}  // namespace settings
