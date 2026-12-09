// =============================================================================
// test_atomic_write - IMP-3: escritura atomica compartida (Utils/AtomicWrite.h).
//
// Logica pura (std + filesystem), sin GL ni red. Clave en Windows: reescribir
// un destino existente DEBE funcionar (rename no reemplaza alli) y no debe
// quedar ningun .tmp.
// =============================================================================
#include "Utils/AtomicWrite.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <thread>
#include <vector>

static int g_ok = 0, g_fail = 0;
static void check_bool(const char* what, bool cond) {
    (cond ? g_ok : g_fail)++;
    std::printf("[%s] %s\n", cond ? "OK" : "FAIL", what);
}

static std::string readAll(const std::filesystem::path& p) {
    std::ifstream f(p, std::ios::binary);
    return std::string((std::istreambuf_iterator<char>(f)),
                       std::istreambuf_iterator<char>());
}

static std::filesystem::path freshDir() {
    namespace fs = std::filesystem;
    static int n = 0;
    fs::path d = fs::temp_directory_path() / ("atomic_write_test_" + std::to_string(n++));
    fs::remove_all(d);
    return d;
}

static int countTmp(const std::filesystem::path& dir) {
    namespace fs = std::filesystem;
    int n = 0;
    std::error_code ec;
    for (const auto& e : fs::directory_iterator(dir, ec)) {
        if (e.path().filename().string().find(".tmp") != std::string::npos) n++;
    }
    return n;
}

int main() {
    namespace fs = std::filesystem;

    // 1) Escritura nueva + reescritura del MISMO destino (caso Windows).
    {
        const fs::path d = freshDir();
        const fs::path dst = d / "sub" / "file.bin";   // crea directorios padre
        const std::string a = "AAAA";
        const std::string b = "BBBBBBBB";
        check_bool("writeBytes crea padre y escribe",
                   atomicwrite::writeBytes(dst, a.data(), a.size()));
        check_bool("contenido inicial", readAll(dst) == a);
        check_bool("reescritura del mismo destino",
                   atomicwrite::writeBytes(dst, b.data(), b.size()));
        check_bool("contenido reemplazado", readAll(dst) == b);
        check_bool("sin .tmp huerfano", countTmp(dst.parent_path()) == 0);
        fs::remove_all(d);
    }

    // 2) Destino vacio (size 0) valido.
    {
        const fs::path d = freshDir();
        const fs::path dst = d / "empty.bin";
        check_bool("size 0 escribe", atomicwrite::writeBytes(dst, nullptr, 0));
        check_bool("size 0 contenido vacio", readAll(dst).empty());
        fs::remove_all(d);
    }

    // 3) Escritores concurrentes a destinos distintos: todos completos.
    {
        const fs::path d = freshDir();
        fs::create_directories(d);
        const int kN = 8;
        std::vector<std::thread> th;
        for (int i = 0; i < kN; i++) {
            th.emplace_back([d, i]() {
                const std::string payload(1024, (char)('a' + i));
                atomicwrite::writeBytes(d / ("f" + std::to_string(i) + ".bin"),
                                        payload.data(), payload.size());
            });
        }
        for (auto& t : th) t.join();
        int good = 0;
        for (int i = 0; i < kN; i++) {
            const std::string want(1024, (char)('a' + i));
            if (readAll(d / ("f" + std::to_string(i) + ".bin")) == want) good++;
        }
        check_bool("8 escritores concurrentes: 8 ficheros completos", good == kN);
        check_bool("sin .tmp tras concurrencia", countTmp(d) == 0);
        fs::remove_all(d);
    }

    // 4) Escritores concurrentes al MISMO destino: el contenido final es
    //    integro (uno de los payloads), nunca una mezcla.
    {
        const fs::path d = freshDir();
        fs::create_directories(d);
        const fs::path dst = d / "same.bin";
        const int kN = 8;
        std::vector<std::thread> th;
        for (int i = 0; i < kN; i++) {
            th.emplace_back([dst, i]() {
                const std::string payload(4096, (char)('a' + i));
                for (int r = 0; r < 5; r++)
                    atomicwrite::writeBytes(dst, payload.data(), payload.size());
            });
        }
        for (auto& t : th) t.join();
        const std::string got = readAll(dst);
        bool whole = got.size() == 4096;
        for (size_t i = 1; whole && i < got.size(); i++)
            if (got[i] != got[0]) whole = false;
        check_bool("mismo destino concurrente: contenido integro (no mezcla)", whole);
        check_bool("sin .tmp tras concurrencia al mismo destino", countTmp(d) == 0);
        fs::remove_all(d);
    }

    std::printf("\n%d OK, %d FAIL\n", g_ok, g_fail);
    return g_fail == 0 ? 0 : 1;
}
