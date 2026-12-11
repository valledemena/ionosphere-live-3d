#include "EbroAdapter.h"
#include "Utils/CurlGlobal.h"   // P1-10: init unico thread-safe
#include <curl/curl.h>
#include <cstdio>
#include <cmath>
#include <ctime>
#include <thread>
#include <vector>
#include <string>
#include <algorithm>
#include <utility>
#include <ctime>

#define EBRO_FTP_BASE "ftp://ftpoeb.obsebre.es/ionospheric/"
// FTP anonimo: password = quien somos (convencion de cortesia). La via de
// contacto real para el observatorio es Issues del repositorio (ver README).
#define EBRO_USERPWD  "anonymous:ionosphere-live-3d@users.noreply.github.com"

std::size_t ebro::appendCapped(std::string& buf, const char* data, std::size_t len, std::size_t cap) {
    if (len == 0) return 0;
    if (buf.size() >= cap) return 0;
    std::size_t available = cap - buf.size();
    std::size_t toAppend = (len < available) ? len : available;
    if (toAppend == 0) return 0;
    buf.append(data, toAppend);
    return toAppend;
}

void EbroAdapter::init() {
    curlglobal::ensureInit();   // P1-10 (antes: directo, no thread-safe)
    latest_ = EbroSample{};
    printf("[OK] EbroAdapter initialized (FTP Ebre EB040)\n");
}

static constexpr std::size_t EbroWriteCap = 2u * 1024u * 1024u;
// P0-3: progreso-callback de curl: aborta la transferencia en vuelo cuando
// el adapter se esta destruyendo (shutdown). Devuelve 1 = abortar.
int EbroAdapter::xferCallback(void* clientp, long long, long long, long long,
                        long long) {
    return reinterpret_cast<std::atomic<bool>*>(clientp)->load() ? 1 : 0;
}

size_t EbroAdapter::writeCallback(void* contents, size_t size, size_t nmemb, std::string* userp) {
    std::size_t total = size * nmemb;
    // Tope de cuerpo: un NLST o un SAO no deberian pasar ~ 2 MiB.
    // Si el tope se alcanza, el curl aborta (retorno != total) y fetch()
    // trata la transferencia como si hubiera fallado, sin activar el bloqueo
    // por cuerpo ilegible (anyBody sigue false).
    return ebro::appendCapped(*userp, (const char*)contents, total, EbroWriteCap);
}

bool EbroAdapter::fetchFile(const std::string& fname, std::string& response) {
    CURL* curl = curl_easy_init();
    if (!curl) return false;
    std::string url = std::string(EBRO_FTP_BASE) + fname;
    response.clear();
    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_USERPWD, EBRO_USERPWD);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, writeCallback);
    // P0-3: cancelacion del curl en vuelo (shutdown aborta).
    curl_easy_setopt(curl, CURLOPT_NOPROGRESS, 0L);
    curl_easy_setopt(curl, CURLOPT_XFERINFOFUNCTION, xferCallback);
    curl_easy_setopt(curl, CURLOPT_XFERINFODATA, &cancel_);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 8L);
    curl_easy_setopt(curl, CURLOPT_USERAGENT, "IonosphereLive3D/1.0");
    CURLcode res = curl_easy_perform(curl);
    curl_easy_cleanup(curl);
    if (res != CURLE_OK) { setError(std::string("ftp: ") + curl_easy_strerror(res)); return false; }
    if (response.empty()) { setError("ftp: empty " + fname); return false; }
    return true;
}

// Un unico curl por fetch: NLST del directorio (CURLOPT_DIRLISTONLY) en
// vez de adivinar nombres con un bucle de 12 candidatos.
bool EbroAdapter::listFiles(std::vector<std::string>& names) {
    names.clear();
    CURL* curl = curl_easy_init();
    if (!curl) { setError("curl init failed"); return false; }
    std::string response;
    curl_easy_setopt(curl, CURLOPT_URL, EBRO_FTP_BASE);
    curl_easy_setopt(curl, CURLOPT_USERPWD, EBRO_USERPWD);
    curl_easy_setopt(curl, CURLOPT_DIRLISTONLY, 1L);   // NLST
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, writeCallback);
    // P0-3: cancelacion del curl en vuelo (shutdown aborta).
    curl_easy_setopt(curl, CURLOPT_NOPROGRESS, 0L);
    curl_easy_setopt(curl, CURLOPT_XFERINFOFUNCTION, xferCallback);
    curl_easy_setopt(curl, CURLOPT_XFERINFODATA, &cancel_);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 8L);
    curl_easy_setopt(curl, CURLOPT_USERAGENT, "IonosphereLive3D/1.0");
    CURLcode res = curl_easy_perform(curl);
    curl_easy_cleanup(curl);
    if (res != CURLE_OK) { setError(std::string("ftp nlst: ") + curl_easy_strerror(res)); return false; }
    std::string cur;
    for (char c : response) {
        if (c == '\n') { names.push_back(cur); cur.clear(); }
        else if (c != '\r') cur.push_back(c);   // NLST de FTP separa con CRLF
    }
    if (!cur.empty()) names.push_back(cur);
    return true;
}

// Dias desde 1970-01-01 (algoritmo de Howard Hinnant; el mismo que usaba
// el bloque inline de parseSAO, ahora compartido con el NLST):
static long long daysFromCivil(int y, int m, int dd) {
    y -= m <= 2;
    long long era = (y >= 0 ? y : y - 399) / 400;
    unsigned yoe = (unsigned)(y - era * 400);
    unsigned ddoy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + dd - 1;
    unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + ddoy;
    return era * 146097 + (long long)doe - 719468;
}

// Quita el "nombre\r\n" final de cada linea de un listing NLST (FTP).
static std::string stripEol(std::string s) {
    while (!s.empty() && (s.back() == '\r' || s.back() == '\n' || s.back() == ' '))
        s.pop_back();
    return s;
}

// Timestamp (s epoch UTC) del nombre EB040_YYYYDDDHHMM01.SAO; 0.0 si el
// nombre no tiene la forma esperada. Compartido por parseSAO y pickCandidates.
double EbroAdapter::saoNameTimeUtc(const std::string& fname) {
    std::string b = fname;
    size_t p = b.find("EB040_");
    if (p != std::string::npos) b = b.substr(p + 6);
    size_t d = b.find('.');
    if (d != std::string::npos) b = b.substr(0, d);
    if (b.size() < 13) return 0.0;
    int Y = atoi(b.substr(0, 4).c_str());
    int doy = atoi(b.substr(4, 3).c_str());
    int H = atoi(b.substr(7, 2).c_str());
    int M = atoi(b.substr(9, 2).c_str());
    if (Y < 1990 || doy < 1 || doy > 366 || H > 23 || M > 59) return 0.0;
    return (double)daysFromCivil(Y, 1, 1) * 86400.0 +
           (double)(doy - 1) * 86400.0 + H * 3600.0 + M * 60.0;
}

// Del listing NLST (un nombre por linea), ordena los SAO de mas nuevo a
// mas viejo y queda solo con los <= utc, hasta maxN. Si ningun candidato
// cumple el corte (reloj del servidor adelantado), devuelve los maxN nuevos.
std::vector<std::string> EbroAdapter::pickCandidates(const std::vector<std::string>& listing, double utc, size_t maxN) {
    std::vector<std::pair<double, std::string>> sao;
    for (const std::string& raw : listing) {
        std::string n = stripEol(raw);
        if (n.size() != 23) continue;                          // "EB040_"+13+".SAO"
        if (n.compare(0, 6, "EB040_") != 0) continue;
        if (n.compare(19, 4, ".SAO") != 0) continue;
        double t = saoNameTimeUtc(n);
        if (t <= 0.0) continue;
        sao.push_back({t, n});
    }
    std::sort(sao.begin(), sao.end(),
              [](const std::pair<double, std::string>& a, const std::pair<double, std::string>& b) {
                  return a.first > b.first;
              });
    std::vector<std::string> out;
    for (const auto& e : sao) {
        if (out.size() >= maxN) break;
        if (e.first <= utc) out.push_back(e.second);
    }
    if (out.empty()) {
        for (const auto& e : sao) {
            if (out.size() >= maxN) break;
            out.push_back(e.second);
        }
    }
    return out;
}

static float sfield(const std::vector<std::string>& L, size_t k) {
    if (k >= L.size()) return ebro::nan();
    const std::string& v = L[k];
    if (v.empty()) return ebro::nan();
    float f = (float)atof(v.c_str());
    if (fabsf(f) > 900.0f) return ebro::nan();  // 9999 = N/A
    return f;
}

std::string EbroAdapter::saoFilename(double utc) {
    if (utc < 0.0) return {};
    std::time_t raw = (std::time_t)utc;
    std::tm* tm = std::gmtime(&raw);
    if (!tm) return {};
    char buf[64];
    // EB040_YYYYDDDHHMM01.SAO : minute rounded down to nearest 5
    int min5 = (tm->tm_min / 5) * 5;
    std::snprintf(buf, sizeof(buf), "EB040_%04d%03d%02d%02d01.SAO",
                  1900 + tm->tm_year, tm->tm_yday + 1, tm->tm_hour, min5);
    return std::string(buf);
}

bool EbroAdapter::parseSAO(const std::string& text, const std::string& fname, EbroSample& out) {
    out = EbroSample{};
    // Quitar \r y partir en lineas.
    std::vector<std::string> lines;
    {
        std::string cur;
        for (char c : text) {
            if (c == '\r') continue;
            if (c == '\n') { lines.push_back(cur); cur.clear(); }
            else cur.push_back(c);
        }
        if (!cur.empty()) lines.push_back(cur);
    }
    size_t ff = lines.size();
    for (size_t i = 0; i < lines.size(); i++) {
        if (lines[i].compare(0, 2, "FF") == 0) { ff = i; break; }
    }
    if (ff + 3 >= lines.size()) return false;

    auto split8 = [](const std::string& ln) {
        std::vector<std::string> f;
        for (size_t j = 0; j < ln.size(); j += 8) {
            std::string s = ln.substr(j, 8);
            size_t a = s.find_first_not_of(" \t");
            size_t b = s.find_last_not_of(" \t");
            f.push_back(a == std::string::npos ? "" : s.substr(a, b - a + 1));
        }
        return f;
    };
    std::vector<std::string> L6 = split8(lines[ff + 1]);
    std::vector<std::string> L8 = split8(lines[ff + 3]);

    out.foF2 = sfield(L6, 0);
    out.foF1 = sfield(L6, 1);
    out.mD   = sfield(L6, 2);   // M(D) escalado, directo del SAO
    out.muf  = sfield(L6, 3);
    out.fmin = sfield(L6, 4);
    out.foEs = sfield(L6, 5);
    out.foE  = sfield(L6, 8);   // 9a cifra: antes se leia el M(D) (L6[2]) como foE
    out.fxI  = sfield(L6, 9);
    out.hF   = sfield(L6, 10);
    out.hF2  = sfield(L6, 11);
    out.hE   = sfield(L6, 12);
    out.hEs  = sfield(L6, 13);
    out.hmF2 = sfield(L8, 1);
    out.B0   = sfield(L8, 10);
    out.B1   = sfield(L8, 11);
    if (std::isnan(out.mD) && !std::isnan(out.muf) && !std::isnan(out.foF2) && out.foF2 > 0.0f)
        out.mD = out.muf / out.foF2;   // fallback si el SAO no trae M(D)

    // Timestamp del nombre via saoNameTimeUtc (compartido con el NLST).
    out.timeUtc = saoNameTimeUtc(fname);

    out.sourceFile = fname;
    out.valid = !std::isnan(out.foF2) || !std::isnan(out.muf) || !std::isnan(out.hmF2);
    return out.valid;
}

bool EbroAdapter::fetch(double utc) {
    // Camino normal (RETR del nombre previsible): no lee el NLST (792 KB por
    // sondeo del directorio). Si el RETR cuelga/caea se prueba la franja de
    // 5 min anterior; el NLST solo sirve de resyncronizacion (arranque, dos
    // fallos en red seguidos o expiracion de 1 h).
    // Bloqueo activo (respuesta ilegible hace poco): no tocar el FTP.
    if (isBlocked(utc)) {
        fprintf(stderr, "[Ebro] bloqueo activo hasta %.0f\n", blockedUntilUtc());
        return false;
    }
    bool anyBody = false;           // llego algun cuerpo?
    bool succeeded = false;
    int  netFailures = 0;
    std::string lastError;

    auto tryCandidate = [&](const std::string& fn) {
        if (fn.empty()) return false;
        std::string body;
        if (!fetchFile(fn, body)) { netFailures++; return false; }   // red/poke -> siguiente
        anyBody = true;
        EbroSample s;
        if (parseSAO(body, fn, s)) {
            std::lock_guard<std::mutex> lk(mutex_);
            latest_ = s; lastFetchUtc_ = utc; blockedUntilUtc_ = 0.0;
            error_.clear();
            printf("[Ebro] %s: foF2=%.2f MUF=%.1f hmF2=%.0f foEs=%.2f\n",
                   fn.c_str(), s.foF2, s.muf, s.hmF2, s.foEs);
            return true;
        }
        // cuerpo ilegible (SAO a medio escribir): cae al siguiente.
        return false;
    };

    // 1) Camino normal: el nombre sale de la franja de 5 min.
    for (int i = 0; i < 2 && !succeeded; ++i) {
        if (tryCandidate(saoFilename(utc - i * 300.0))) succeeded = true;
    }

    // 2) Resincronizacion por NLST solo si hace falta: arranque, dos fallos
    // seguidos, una hora sin listar, o no hubo dato.
    bool expiredList = lastListUtc_ == 0.0 || (utc - lastListUtc_ > 3600.0);
    bool needsList = !succeeded && (netFailures >= 2 || expiredList);
    if (needsList) {
        std::vector<std::string> names;
        if (listFiles(names)) {
            lastListUtc_ = utc;
            const std::vector<std::string> cands = pickCandidates(names, utc, 2);
            for (const std::string& fn : cands) {
                if (succeeded) break;
                if (tryCandidate(fn)) succeeded = true;
            }
        } else {
            netFailures++;
        }
    }

    // 3) Contra el colapso de error_: si ni un body llego, error_ ya lleva
    // el mensaje de curl (o se pone uno generico); si alguno llego y nadie
    // parseo, es ilegible -> bloqueo 2h.
    if (!succeeded) {
        if (anyBody) noteUnreadable(utc);
        else if (error_.empty()) setError("no SAO found (expected + NLST)");
    }
    fprintf(stderr, "[Ebro] %s\n", getErrorMessage().c_str());
    return succeeded;
}

void EbroAdapter::fetchAsync(double utc) {
    if (fetching_.exchange(true)) return;   // ya en curso
    // P0-3: el gate fetching_ garantiza que el worker anterior ya termino;
    // el join es formal (nunca deberia bloquear aqui).
    if (worker_.joinable()) worker_.join();
    cancel_.store(false);   // P0-3: nueva descarga, sin cancelacion
    worker_ = std::thread([this, utc]() {
        fetch(utc);
        fetching_.store(false);
    });
}

EbroSample EbroAdapter::getLatest() const {
    std::lock_guard<std::mutex> lk(mutex_);
    return latest_;
}

void EbroAdapter::setError(const std::string& msg) {
    std::lock_guard<std::mutex> lk(mutex_);
    error_ = msg;
}

void EbroAdapter::noteUnreadable(double utcNow) {
    std::lock_guard<std::mutex> lk(mutex_);
    blockedUntilUtc_ = utcNow + 7200.0;
    error_ = "respuesta ilegible (bloqueo 2 h)";
}

bool EbroAdapter::isBlocked(double utcNow) const {
    std::lock_guard<std::mutex> lk(mutex_);
    return blockedUntilUtc_ > utcNow;
}

double EbroAdapter::blockedUntilUtc() const {
    std::lock_guard<std::mutex> lk(mutex_);
    return blockedUntilUtc_;
}

std::string EbroAdapter::getErrorMessage() const {
    std::lock_guard<std::mutex> lk(mutex_);
    return error_;
}
