#pragma once
#include <string>
#include <mutex>
#include <atomic>
#include <thread>
#include <limits>
#include <vector>

// Perfil ionosferico completo de EB040 (Roquetas) via FTP directo del
// Observatori de l'Ebre. Formato SAO4 (DPS-4D ARTIST 5); el orden de
// campos de abajo esta verificado contra las 4 capturas reales de
// tests/fixtures/ebro/ (invariante MUF(D) = foF2 x M(D) ÃƒÆ’Ã†â€™Ãƒâ€ Ã¢â‚¬â„¢ÃƒÆ’Ã‚Â¢ÃƒÂ¢Ã¢â‚¬Å¡Ã‚Â¬Ãƒâ€¦Ã‚Â¡ÃƒÆ’Ã†â€™ÃƒÂ¢Ã¢â€šÂ¬Ã…Â¡ÃƒÆ’Ã¢â‚¬Å¡Ãƒâ€šÃ‚Â±1%).
//   L6 (1a linea tras FF), campos de 8 chars. Orden verificado con las
//   4 capturas reales (MUF(D) = foF2 x M(D) en las cuatro, ÃƒÆ’Ã†â€™Ãƒâ€ Ã¢â‚¬â„¢ÃƒÆ’Ã‚Â¢ÃƒÂ¢Ã¢â‚¬Å¡Ã‚Â¬Ãƒâ€¦Ã‚Â¡ÃƒÆ’Ã†â€™ÃƒÂ¢Ã¢â€šÂ¬Ã…Â¡ÃƒÆ’Ã¢â‚¬Å¡Ãƒâ€šÃ‚Â±1%):
//     [0] foF2   [1] foF1  [2] M(D)   [3] MUF(D) [4] fmin  [5] foEs
//     [6] fminF  [7] fminE [8] foE   [9] fxI   [10] h'F  [11] h'F2
//     [12] h'E   [13] h'Es
//   L8 (3a linea tras FF): [1] hmF2  [10] B0  [11] B1
// 9999 = N/A -> NaN. M(D) sale del SAO (L6[2]); MUF/foF2 solo fallback.
//
// Fuente primaria (sin intermediarios): ftp://ftpoeb.obsebre.es/ionospheric/
//   ficheros EB040_YYYYDDDHHMM01.SAO cada 5 min (MM redondeado a 5).
// GIRO: getbest GET desde M4 (ver GiroAdapter), sin fallback DIDBase/scaled.php.
namespace ebro {
inline float nan() { return std::numeric_limits<float>::quiet_NaN(); }
std::size_t appendCapped(std::string& buf, const char* data, std::size_t len, std::size_t cap);
}

struct EbroSample {
    float foF2 = ebro::nan();
    float foF1 = ebro::nan();
    float foE = ebro::nan();
    float muf = ebro::nan();    // MUF(D) directo del SAO
    float foEs = ebro::nan();
    float fmin = ebro::nan();
    float fxI = ebro::nan();
    float hF = ebro::nan();
    float hF2 = ebro::nan();
    float hE = ebro::nan();
    float hEs = ebro::nan();
    float hmF2 = ebro::nan();
    float B0 = ebro::nan();
    float B1 = ebro::nan();
    float mD = ebro::nan();     // M(D) del SAO (L6[2]; fallback MUF/foF2)
    double timeUtc = 0.0;       // del nombre de fichero
    bool valid = false;
    std::string sourceFile;
};

class EbroAdapter {
public:
    void init();
    // P0-3: el adapter no puede destruirse con un fetch detached en vuelo
    // (use-after-free en shutdown). Espera al fetch en curso: peor caso de
    // espera = timeout HTTP de este adapter (curl CURLOPT_TIMEOUT).
    ~EbroAdapter() { cancel_.store(true);   // P0-3: aborta el curl en vuelo antes del join
    if (worker_.joinable()) worker_.join(); }
    // Un NLST para ver lo que hay y un RETR del mas nuevo (con 1 fallback
    // al anterior si el parse falla). Bloqueante: NLST + hasta 2 RETR, o sea
    // 3 transferencias de 8 s max (preferir fetchAsync desde la app).
    bool fetch(double utc);
    // Igual pero en hilo background (no bloquea el render). Safe concurrente.
    void fetchAsync(double utc);
    bool isFetching() const { return fetching_; }
    EbroSample getLatest() const;
    double getLastFetchTime() const { std::lock_guard<std::mutex> lk(mutex_); return lastFetchUtc_; }
    bool isSimulated() const { return !getLatest().valid; }
    std::string getErrorMessage() const;

    // "Transferencia OK pero cuerpo ilegible": mismo trato que el
    // unreadableBody de TLE. hold de 2 h sin reintentar el FTP.
    bool isBlocked(double utcNow) const;      // false si nunca se bloqueo
    double blockedUntilUtc() const;           // 0.0 si no hay bloqueo
    // Publico para poder probar el bloqueo sin red (noteUnreadable solo
    // fija timestamps; fetch es quien lo llama con un cuerpo ilegible).
    void noteUnreadable(double utcNow);

    // NLST: el servidor lista un nombre por linea (CRLF en FTP). pickCandidates
    // filtra a los SAO con la forma EB040_YYYYDDDHHMM01, orden nuevo->viejo y
    // solo <= utc (si el reloj del servidor va adelantado, los mas nuevos).
    static std::vector<std::string> pickCandidates(const std::vector<std::string>& listing, double utc, size_t maxN);
    // Timestamp (s epoch UTC) del nombre EB040_YYYYDDDHHMM01.SAO; 0.0 si invalido.
    static double saoNameTimeUtc(const std::string& name);
    // Nombre previsible para un utc dado (franja de 5 min, minuto redondeado abajo).
    // Camino normal del adaptador: un RETR por sondeo, sin leer el directory.
    static std::string saoFilename(double utc);
    static bool parseSAO(const std::string& text, const std::string& fname, EbroSample& out);

private:
    static int xferCallback(void* clientp, long long dlt, long long dln,
                            long long ult, long long uln);
    static size_t writeCallback(void* contents, size_t size, size_t nmemb, std::string* userp);
    // Escritura unica de error_, siempre bajo mutex_ (fetch async + UI leen).
    void setError(const std::string& msg);

protected:
    // Seam de transporte: los tests los sobreescriben con stubs para cubrir
    // fetch() sin red. El codigo real de curl sigue siendo este por defecto.
    virtual bool fetchFile(const std::string& fname, std::string& response);
    virtual bool listFiles(std::vector<std::string>& names);   // un curl (NLST) por fetch

    mutable std::mutex mutex_;
    EbroSample latest_;
    std::atomic<bool> fetching_{false};
    std::thread worker_;   // P0-3: joinable (antes detach)
    std::atomic<bool> cancel_{false};   // P0-3: aborta el curl en vuelo al destruir
    double lastFetchUtc_ = 0.0;
    double blockedUntilUtc_ = 0.0;
    std::string error_;
    double lastListUtc_ = 0.0;
};
