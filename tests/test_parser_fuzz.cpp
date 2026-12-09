// =============================================================================
// test_parser_fuzz - M-13: fuzzing ligero y DETERMINISTA de parsers.
//
// Sin red, sin GL, sin libFuzzer: LCG con semilla fija. Corpus = una entrada
// VALIDA conocida + mutaciones (bit flips, inserciones, truncados) + basura
// pura. Criterio (falsable):
//   1. Ningun parser crashea ni cuelga con basura (el test termina).
//   2. Si un parser declara exito, sus salidas son FINITAS y coherentes
//      (nunca "valido" con NaN/inf/tamanos imposibles).
// Un fallo del criterio 2 es un bug real: el parser acepto corrupcion.
// =============================================================================
#include "Data/FetchGate.h"
#include "Data/FetchState.h"
#include "Data/IrtamCoeffParse.h"
#include "Data/TecCache.h"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

static int g_ok = 0, g_fail = 0;
static void check_bool(const char* what, bool cond) {
    (cond ? g_ok : g_fail)++;
    std::printf("[%s] %s\n", cond ? "OK" : "FAIL", what);
}

static uint32_t g_seed = 0x5EED1963u;
static uint32_t rnd() {
    g_seed = g_seed * 1664525u + 1013904223u;
    return g_seed;
}

// Alfabeto hostil pero con tokens que aparecen en los formatos reales.
static const char kAlpha[] =
    "0123456789abcdefABCDEF.,:;-_+=[]{}()\"' \t\n\r/\\eEinfNaNnulltruefalse";
static char rndChar() { return kAlpha[rnd() % (sizeof(kAlpha) - 1)]; }

static std::string randomText(std::size_t maxLen) {
    const std::size_t n = rnd() % maxLen;
    std::string s;
    s.reserve(n);
    for (std::size_t i = 0; i < n; i++) s.push_back(rndChar());
    return s;
}

// Mutaciones acotadas sobre una entrada valida.
static std::string mutate(const std::string& base) {
    std::string s = base;
    const int ops = 1 + (int)(rnd() % 4);
    for (int i = 0; i < ops; i++) {
        switch (rnd() % 4) {
            case 0:
                if (!s.empty()) s[rnd() % s.size()] = rndChar();
                break;
            case 1:
                s.insert(s.empty() ? 0 : rnd() % s.size(), 1, rndChar());
                break;
            case 2:
                if (s.size() > 4) s.erase(rnd() % (s.size() - 1), 1 + rnd() % 4);
                break;
            case 3:
                if (s.size() > 2) s.resize(1 + rnd() % (s.size() - 1));
                break;
        }
    }
    if (s.size() > 8192) s.resize(8192);
    return s;
}

int main() {
    namespace fs = std::filesystem;
    const fs::path dir = fs::temp_directory_path() / ("parser_fuzz_" + std::to_string(rnd()));
    fs::create_directories(dir);

    // ---------------- FetchState (texto) ----------------
    {
        const fs::path seedPath = dir / "seed_state.txt";
        fetchgate::State seed;
        seed.lastAttemptUtc = 1793349002.5;
        seed.lastSuccessUtc = 1793348900.0;
        seed.blockedUntilUtc = 1793350000.0;
        seed.lastHttp = 429;
        seed.lastCurl = 0;
        seed.retryFails = 2;
        seed.blockedBy = "host";
        fetchstate::save(seedPath, "k", seed);
        std::ifstream in(seedPath, std::ios::binary);
        const std::string base((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());

        int valid = 0;
        bool invariants = true;
        const fs::path p = dir / "state.txt";
        for (int it = 0; it < 300; it++) {
            const std::string text = (it % 10 == 9) ? randomText(2000) : (it % 10 == 5 ? base : mutate(base));
            std::ofstream f(p, std::ios::binary | std::ios::trunc);
            f << text;
            f.close();
            fetchgate::State out;
            if (fetchstate::load(p, "k", out)) {
                valid++;
                invariants = invariants && std::isfinite(out.lastAttemptUtc) &&
                             std::isfinite(out.lastSuccessUtc) &&
                             std::isfinite(out.blockedUntilUtc) && out.retryFails >= 0 &&
                             (out.blockedBy == "own" || out.blockedBy == "host" ||
                              out.blockedBy == "none");
            }
        }
        check_bool("FetchState: basura/mutaciones no crashea", true);
        check_bool("FetchState: si valida, valores finitos y coherentes", invariants);
        std::printf("  FetchState: %d/300 validos (base %d bytes)\n", valid, (int)base.size());
    }

    // ---------------- TecCache (binario) ----------------
    {
        const fs::path cacheDir = dir / "tec";
        teccache::Frame sf;
        sf.epoch = 1789000000.0;
        sf.w = 4;
        sf.h = 3;
        sf.v.assign(12, 0.5f);
        teccache::saveFrame(cacheDir.string(), sf);
        const fs::path seedPath = cacheDir / teccache::frameName(sf.epoch);
        std::ifstream in(seedPath, std::ios::binary);
        std::string base((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());

        int valid = 0;
        bool invariants = true;
        const fs::path p = dir / "frame.bin";
        for (int it = 0; it < 300; it++) {
            std::string bytes;
            if (it % 10 == 9) {
                const std::size_t n = rnd() % 512;
                for (std::size_t i = 0; i < n; i++) bytes.push_back((char)(rnd() & 0xff));
            } else {
                bytes = (it % 10 == 5) ? base : mutate(base);
            }
            std::ofstream f(p, std::ios::binary | std::ios::trunc);
            f.write(bytes.data(), (std::streamsize)bytes.size());
            f.close();
            teccache::Frame out;
            if (teccache::loadFrame(p.string(), out)) {
                valid++;
                invariants = invariants && std::isfinite(out.epoch) && out.epoch > 0.0 &&
                             out.w > 0 && out.h > 0 && out.w <= 4096 && out.h <= 4096 &&
                             out.v.size() == (std::size_t)out.w * (std::size_t)out.h;
            }
        }
        check_bool("TecCache: basura/mutaciones no crashea", true);
        check_bool("TecCache: si valida, epoch/tamano coherentes", invariants);
        std::printf("  TecCache: %d/300 validos (base %d bytes)\n", valid, (int)base.size());
    }

    // ---------------- IRTAM coeffs (texto) ----------------
    {
        std::string base;
        base += "#START_HEADER\n";
        base += "# GLOBAL IONOSPHERE RADIO OBSERVATORY (G.I.R.O.)\n";
        base += "# Generated by GambitCoefficients_Servlet X 0.3b on 2026-09-14T10:06:23.523Z\n";
        base += "# Ionospheric Characteristic: foF2 [MHz]\n";
        base += "# Time of Validity 2026-09-10T12:00:00.000Z\n";
        base += "# Assimilative Engine: NECTAR v0.2A_D3/1\n";
        base += "# Earth Grid: 46 lats x 45 lons\n";
        base += "# Expansion Basis: JonesGallet_LinTrend\n";
        base += "# Basis Lengths: 2(temporal) x 3(spatial)\n";
        base += "#END_HEADER\n";
        base += "8.36785345 4.0 4.38351913e-02 2.0 3.0 4.0\n";

        int valid = 0;
        bool invariants = true;
        for (int it = 0; it < 300; it++) {
            const std::string text = (it % 10 == 9) ? randomText(4000) : (it % 10 == 5 ? base : mutate(base));
            irtamcoeff::Message m;
            std::string err;
            if (irtamcoeff::parseMessage(text, m, err)) {
                valid++;
                for (double c : m.coeffs) invariants = invariants && std::isfinite(c);
            }
        }
        check_bool("IRTAM: basura/mutaciones no crashea", true);
        check_bool("IRTAM: si valida, coeficientes finitos", invariants);
        std::printf("  IRTAM: %d/300 validos (base %d bytes)\n", valid, (int)base.size());
    }

    std::error_code ec;
    fs::remove_all(dir, ec);
    std::printf("\n%d OK, %d FAIL\n", g_ok, g_fail);
    return g_fail == 0 ? 0 : 1;
}
