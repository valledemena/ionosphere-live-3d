#include "AuroraAdapter.h"
#include "AuroraParse.h"        // T-3: parseOvation puro (declaracion compartida)
#include "Utils/CurlGlobal.h"   // P1-10: init unico thread-safe
#include <curl/curl.h>
#include <algorithm>
#include <cctype>
#include <cerrno>
#include <cmath>
#include <cstdio>
#include <cstdlib>

#define OVATION_URL "https://services.swpc.noaa.gov/json/ovation_aurora_latest.json"

static void skipWsCl(const std::string& s, size_t& i) {
    while (i < s.size() && (s[i] == ' ' || s[i] == '\t' || s[i] == '\n' ||
                            s[i] == '\r' || s[i] == ':' || s[i] == ',' ||
                            s[i] == '[' || s[i] == ']')) i++;
}

static bool readNumber(const std::string& s, size_t& i, double& out) {
    skipWsCl(s, i);
    const char* begin = s.c_str() + i;
    errno = 0;
    char* end = nullptr;
    const double v = std::strtod(begin, &end);
    if (end == begin || errno == ERANGE || !std::isfinite(v)) return false;
    i += static_cast<size_t>(end - begin);
    out = v;
    return true;
}

// P3-4 (bug hunt 2026-12-10): dias del mes, febrero bisiesto gregoriano
// (divisible por 4, salvo siglo no divisible por 400).
static int daysInMonth(int y, int m) {
    static const int kDays[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (m == 2 && ((y % 4 == 0 && y % 100 != 0) || (y % 400 == 0))) return 29;
    return kDays[m - 1];
}

namespace auroraparse {

double isoToEpoch(const std::string& t) {
    if (t.size() < 19) return 0.0;
    auto isNum = [&](size_t pos, size_t n) {
        if (pos + n > t.size()) return false;
        for (size_t k = 0; k < n; ++k) if (!std::isdigit((unsigned char)t[pos + k])) return false;
        return true;
    };
    if (!isNum(0,4) || t[4] != '-' || !isNum(5,2) || t[7] != '-' || !isNum(8,2) ||
        (t[10] != 'T' && t[10] != ' ') || !isNum(11,2) || t[13] != ':' || !isNum(14,2) || t[16] != ':' || !isNum(17,2))
        return 0.0;
    const int Y  = std::atoi(t.substr(0, 4).c_str());
    const int Mo = std::atoi(t.substr(5, 2).c_str());
    const int D  = std::atoi(t.substr(8, 2).c_str());
    const int H  = std::atoi(t.substr(11, 2).c_str());
    const int Mi = std::atoi(t.substr(14, 2).c_str());
    const int S  = std::atoi(t.substr(17, 2).c_str());
    // P3-4: el dia se valida contra el mes (antes D > 31 dejaba pasar
    // 2026-04-31 y 2025-02-29, que daysFromCivil convertia en rollover
    // silencioso) y S == 60 (segundo bisiesto) se rechaza: sumaba 60 s y
    // desplazaba el timestamp un minuto.
    if (Mo < 1 || Mo > 12 || D < 1 || D > daysInMonth(Y, Mo) || H < 0 || H > 23 ||
        Mi < 0 || Mi > 59 || S < 0 || S > 59)
        return 0.0;
    auto daysFromCivil = [](int y, int m, int d) -> long long {
        y -= m <= 2;
        long long era = (y >= 0 ? y : y - 399) / 400;
        unsigned yoe = (unsigned)(y - era * 400);
        unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
        unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
        return era * 146097 + (long long)doe - 719468;
    };
    return (double)daysFromCivil(Y, Mo, D) * 86400.0 + H * 3600.0 + Mi * 60.0 + S;
}

}  // namespace auroraparse

AuroraAdapter::AuroraAdapter() = default;

void AuroraAdapter::init() {
    curlglobal::ensureInit();   // P1-10 (antes: directo, no thread-safe)
    grid_.width = gridW_;
    grid_.height = gridH_;
    grid_.values.assign(gridW_ * gridH_, 0.0f);
    grid_.valid = false;
    printf("[OK] AuroraAdapter initialized (%dx%d)\n", gridW_, gridH_);
}

size_t AuroraAdapter::writeCallback(void* contents, size_t size, size_t nmemb, std::string* userp) {
    size_t total = size * nmemb;
    userp->append((char*)contents, total);
    return total;
}

bool AuroraAdapter::fetchURL(const std::string& url, std::string& response) {
    CURL* curl = curl_easy_init();
    if (!curl) return false;
    response.clear();
    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, writeCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 15L);
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl, CURLOPT_USERAGENT, "IonosphereLive3D/1.0");
    CURLcode res = curl_easy_perform(curl);
    long http = 0;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &http);
    curl_easy_cleanup(curl);
    if (res != CURLE_OK) { error_ = std::string("curl: ") + curl_easy_strerror(res); return false; }
    if (http != 200) { error_ = "HTTP " + std::to_string(http); return false; }
    return true;
}

// T-3 (bug hunt 2026-12-10): parseOvation extraido a funcion libre PURE
// (sin estado de instancia): testable sin red/curl. El metodo de la clase
// delega. Mismo cuerpo, con W/H/ GridData& explicitos.
// NOTA del parser (fragilidad conocida del informe): el timestamp busca
// "Forecast Time" + offset fijo de 15 chars; un feed con campos extra o key
// renombrada cae a ts=0 y el grid usa el utc del fetch (fallback ya
// existente). El test pinea el comportamiento con variantes malformadas.
namespace auroraparse {

bool parseOvation(const std::string& json, double utc, int gridW, int gridH,
                               GridData& grid, std::string& err) {
    grid.width = gridW;
    grid.height = gridH;
    grid.values.assign(gridW * gridH, 0.0f);
    grid.valid = false;
    grid.timestamp = 0.0;

    size_t coordPos = json.find("\"coordinates\"");
    if (coordPos == std::string::npos) { err = "sin coordinates"; return false; }

    // Timestamp del pronostico ("Forecast Time":"...Z").
    double ts = 0.0;
    size_t ft = json.find("\"Forecast Time\"");
    if (ft != std::string::npos) {
        size_t q1 = json.find('"', ft + 15);
        if (q1 != std::string::npos) {
            size_t q2 = json.find('"', q1 + 1);
            if (q2 != std::string::npos) ts = isoToEpoch(json.substr(q1 + 1, q2 - q1 - 1));
        }
    }

    size_t pos = coordPos;
    size_t n = 0;
    while (true) {
        pos = json.find('[', pos);
        if (pos == std::string::npos) break;
        size_t i = pos + 1;
        // Evitar el array exterior: debe seguir un numero, no otro '['.
        size_t j = i;
        while (j < json.size() && (json[j] == ' ' || json[j] == '\n' || json[j] == '\r' || json[j] == '\t')) j++;
        if (j >= json.size()) break;
        if (json[j] == '[') { pos = i; continue; }
        double lon = 0.0;
        if (!readNumber(json, i, lon)) { pos = i; continue; }
        // Tras el primer numero debe venir ',' (triplete) y no ']' (cierre).
        size_t k = i;
        while (k < json.size() && (json[k] == ' ' || json[k] == '\n' || json[k] == '\r' || json[k] == '\t')) k++;
        if (k >= json.size() || json[k] != ',') { pos = i; continue; }
        double lat = 0.0;
        double val = 0.0;
        if (!readNumber(json, i, lat)) { pos = i; continue; }
        if (!readNumber(json, i, val)) { pos = i; continue; }
        pos = i;

        if (!std::isfinite(lon) || !std::isfinite(lat) || !std::isfinite(val)) continue;
        if (lon < 0.0 || lon > 360.0 || lat < -90.0 || lat > 90.0) continue;
        if (val < 0.0) val = 0.0;
        const double lonE = (lon > 180.0) ? lon - 360.0 : lon;  // 0..360 -> -180..180
        int lonIdx = (int)floor((lonE + 180.0) / 5.0);
        int latIdx = (int)floor((lat + 90.0) / 2.5);
        lonIdx = std::max(0, std::min(gridW - 1, lonIdx));
        latIdx = std::max(0, std::min(gridH - 1, latIdx));
        const int idx = latIdx * gridW + lonIdx;
        if ((float)val > grid.values[idx]) grid.values[idx] = (float)val;  // max: borde nitido
        n++;
    }
    if (n == 0) { err = "sin tripletes"; return false; }

    const double tsSafe = (std::isfinite(ts) && ts > 0.0) ? ts : ((std::isfinite(utc) && utc > 0.0) ? utc : 0.0);
    grid.timestamp = tsSafe;
    grid.valid = true;
    return true;
}

// P3-3: una sola pasada, sin allocaciones. Cobertura = celdas con valor > 0
// (el parser nunca escribe negativos; el clamp de val < 0 ya existe).
GridStats gridStats(const GridData& grid) {
    GridStats st;
    st.cells = (int)grid.values.size();
    if (grid.values.empty()) return st;
    st.minValue = grid.values[0];
    st.maxValue = grid.values[0];
    for (float v : grid.values) {
        st.minValue = fminf(st.minValue, v);
        st.maxValue = fmaxf(st.maxValue, v);
        if (v > 0.0f) st.nonZeroCells++;
    }
    return st;
}

}  // namespace auroraparse

bool AuroraAdapter::parseOvation(const std::string& json, double utc) {
    // Delega en la funcion libre pura (T-3): mismo cuerpo, sin estado.
    return auroraparse::parseOvation(json, utc, gridW_, gridH_, grid_, error_);
}

bool AuroraAdapter::fetchAurora(double utc) {
    std::string js;
    if (!fetchURL(OVATION_URL, js)) {
        fprintf(stderr, "[AuroraAdapter] Download failed: %s\n", error_.c_str());
        grid_.valid = false;
        grid_.timestamp = 0.0;
        grid_.values.assign(gridW_ * gridH_, 0.0f);
        return false;
    }
    if (!parseOvation(js, utc)) {
        fprintf(stderr, "[AuroraAdapter] Parse failed: %s\n", error_.c_str());
        // parseOvation ya deja grid_.valid=false; reforzamos por claridad.
        grid_.valid = false;
        grid_.timestamp = 0.0;
        return false;
    }
    const auroraparse::GridStats st = auroraparse::gridStats(grid_);
    lastFetchUtc_ = utc;
    simulated_ = false;
    error_.clear();
    printf("[AuroraAdapter] Ovation OK (%dx%d): min=%.1f max=%.1f cobertura=%d/%d celdas\n",
           grid_.width, grid_.height, st.minValue, st.maxValue, st.nonZeroCells, st.cells);
    return true;
}
