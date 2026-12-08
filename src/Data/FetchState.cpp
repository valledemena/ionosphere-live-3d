// C2a: estado de la puerta de red (implementacion; ver FetchState.h).
#include "Data/FetchState.h"

#include <atomic>
#include <mutex>
#include <cerrno>
#include <cctype>
#include <climits>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <string>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

namespace fetchstate {
namespace {

constexpr const char* kHeader = "# fetch-state v2";

static inline bool isSpaceChar(char c) {
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

bool parseKeyValue(const std::string& line, std::string& key, std::string& val) {
    const size_t eq = line.find('=');
    if (eq == std::string::npos) return false;
    size_t ks = 0;
    while (ks < eq && isSpaceChar(line[ks])) ks++;
    size_t ke = eq;
    while (ke > ks && isSpaceChar(line[ke - 1])) ke--;
    size_t vs = eq + 1;
    while (vs < line.size() && isSpaceChar(line[vs])) vs++;
    size_t ve = line.size();
    while (ve > vs && isSpaceChar(line[ve - 1])) ve--;
    key.assign(line, ks, ke - ks);
    val.assign(line, vs, ve - vs);
    return !key.empty() && !val.empty();
}

double toNum(const std::string& v, double fallback) {
    if (v.empty()) return fallback;
    errno = 0;
    char* end = nullptr;
    const double d = std::strtod(v.c_str(), &end);
    if (end == v.c_str() || *end != '\0') return fallback;
    if (errno == ERANGE || !std::isfinite(d)) return fallback;
    return d;
}

int toInt(const std::string& v, int fallback) {
    if (v.empty()) return fallback;
    errno = 0;
    char* end = nullptr;
    const long n = std::strtol(v.c_str(), &end, 10);
    if (end == v.c_str() || *end != '\0') return fallback;
    if (errno == ERANGE || n < static_cast<long>(INT_MIN) || n > static_cast<long>(INT_MAX)) return fallback;
    return static_cast<int>(n);
}

}  // namespace

bool save(const std::filesystem::path& path, const std::string& key,
          const fetchgate::State& st) {
    namespace fs = std::filesystem;
    // B1 residual: serializa el ciclo lectura-modificacion-escritura dentro del
    // proceso (varios hilos pueden guardar puertas distintas a la vez). El
    // reemplazo atomico del fichero evita la ventana remove+rename de Windows.
    // Entre procesos distintos no se sincroniza (fuera de alcance declarado).
    static std::mutex saveMutex;
    const std::lock_guard<std::mutex> saveLock(saveMutex);
    std::error_code ec;
    if (path.has_parent_path()) fs::create_directories(path.parent_path(), ec);
    if (ec) return false;

    const std::string prefix = key.empty() ? std::string() : (key + ".");

    // Lectura-modificacion-escritura: el fichero guarda varias puertas
    // (celestrak.active, celestrak.satnogs), asi que solo se reemplazan las
    // claves de `key` y se conservan las demas tal cual. Reescribir el fichero
    // entero borraria la otra puerta.
    std::vector<std::string> keep;
    {
        std::ifstream in(path, std::ios::binary);
        std::string line;
        while (std::getline(in, line)) {
            if (line.empty() || line[0] == '#') continue;
            std::string k, val;
            if (!parseKeyValue(line, k, val)) continue;
            if (!prefix.empty() && k.compare(0, prefix.size(), prefix) == 0) continue;
            keep.push_back(line);
        }
    }

    static std::atomic<unsigned> seq{0};
    fs::path tmp = path;
    tmp += ".tmp." + std::to_string(seq.fetch_add(1, std::memory_order_relaxed));
    {
        std::ofstream f(tmp, std::ios::binary | std::ios::trunc);
        if (!f) {
            std::error_code ec2;
            fs::remove(tmp, ec2);
            return false;
        }
        // Precision completa: con los 6 digitos por defecto, un epoch de
        // 1.79e9 se redondeaba a pasos de ~1000 s y el backoff se corrompia.
        f << std::setprecision(17);
        f << kHeader << '\n';
        for (const std::string& line : keep) f << line << '\n';
        f << prefix << "last_attempt=" << st.lastAttemptUtc << '\n';
        f << prefix << "last_success=" << st.lastSuccessUtc << '\n';
        f << prefix << "blocked_until=" << st.blockedUntilUtc << '\n';
        f << prefix << "blocked_by=" << st.blockedBy << '\n';
        f << prefix << "last_http=" << st.lastHttp << '\n';
        f << prefix << "last_curl=" << st.lastCurl << '\n';
        f << prefix << "retry_fails=" << st.retryFails << '\n';
        if (!f.good()) {
            f.close();
            std::error_code ec2;
            fs::remove(tmp, ec2);
            return false;
        }
    }
    fs::rename(tmp, path, ec);
#ifdef _WIN32
    if (ec) {
        // Windows: rename no reemplaza. MoveFileExW reemplaza de forma atomica
        // (sin ventana en la que un crash pierda el sidecar).
        ec.clear();
        if (::MoveFileExW(tmp.wstring().c_str(), path.wstring().c_str(),
                          MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
            return true;
    }
#endif
    if (ec) {
        // Ultimo recurso: borrar destino y reintentar (ventana no atomica).
        fs::remove(path, ec);
        ec.clear();
        fs::rename(tmp, path, ec);
        if (ec) {
            fs::remove(tmp, ec);
            return false;
        }
    }
    return true;
}

bool load(const std::filesystem::path& path, const std::string& key, fetchgate::State& out) {
    std::ifstream f(path, std::ios::binary);
    if (!f) return false;

    const std::string prefix = key.empty() ? std::string() : (key + ".");
    fetchgate::State st;
    bool sawAny = false;
    std::string line;
    while (std::getline(f, line)) {
        if (line.empty() || line[0] == '#') continue;
        std::string k, val;
        if (!parseKeyValue(line, k, val)) continue;
        if (!prefix.empty()) {
            if (k.compare(0, prefix.size(), prefix) != 0) continue;
            k = k.substr(prefix.size());
        }
        if (k == "last_attempt") {
            st.lastAttemptUtc = toNum(val, st.lastAttemptUtc);
            sawAny = true;
        } else if (k == "last_success") {
            st.lastSuccessUtc = toNum(val, st.lastSuccessUtc);
            sawAny = true;
        } else if (k == "blocked_until") {
            st.blockedUntilUtc = toNum(val, st.blockedUntilUtc);
            sawAny = true;
        } else if (k == "blocked_by") {
            // Tolerante a desapariciones: cualquier valor valido queda y el
            // defecto "own" cubre bloqueos antiguos sin la clave.
            if (val == "own" || val == "host" || val == "none")
                st.blockedBy = val;
            else
                st.blockedBy = "own";
            sawAny = true;
        } else if (k == "last_http") {
            st.lastHttp = toInt(val, st.lastHttp);
            sawAny = true;
        } else if (k == "last_curl") {
            st.lastCurl = toInt(val, st.lastCurl);
            sawAny = true;
        } else if (k == "retry_fails") {
            st.retryFails = toInt(val, st.retryFails);
            if (st.retryFails < 0) st.retryFails = 0;
            sawAny = true;
        }
    }
    if (!sawAny) return false;
    out = st;
    return true;
}

}  // namespace fetchstate
