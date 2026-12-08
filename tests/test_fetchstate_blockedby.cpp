// =============================================================================
// test_fetchstate_blockedby - ida/vuelta de la clave tolerante `blocked_by`
// (FetchState::save/load) + tolerancia a sidecar antiguo y valor invalido.
// Sin red, sin GL.
// =============================================================================
#include "Data/FetchState.h"
#include "Data/FetchGate.h"

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>
#include <thread>
#include <vector>

static int g_ok = 0, g_fail = 0;
static void check_bool(const char* w, bool c) { (c ? g_ok : g_fail)++; printf("[%s] %s\n", c ? "OK":"FAIL", w); }
static void check_str(const char* w, const std::string& a, const std::string& b) {
    bool c = (a == b); (c ? g_ok : g_fail)++; printf("[%s] %s: %s == %s (%s)\n", c ? "OK":"FAIL", w, a.c_str(), b.c_str(), c?"":"MISS");
}
static std::string fresh() {
    static int n=0;
    char b[256]; snprintf(b, sizeof(b), "fs_bb_%d_%d", (int)(std::time(nullptr) & 0xffff), n++);
    std::filesystem::path d = std::filesystem::temp_directory_path() / b;
    std::filesystem::remove_all(d); std::filesystem::create_directories(d);
    return (d / "state").string();
}

int main() {
    std::filesystem::path sp;
    std::string side = fresh();
    sp = side;

    // Ida/vuelta "host".
    {
        fetchgate::State st;
        st.lastAttemptUtc = 1793349002.0;
        st.blockedUntilUtc = 1793349002.0 + 7200.0;
        st.lastHttp = 500;
        st.blockedBy = "host";
        fetchstate::save(sp, "celestrak.amateur", st);
        fetchgate::State out;
        bool ok = fetchstate::load(sp, "celestrak.amateur", out);
        check_bool("carga OK", ok);
        check_str("ida/vuelta blockedBy", out.blockedBy, "host");
        check_bool("ida/vuelta lastAttempt", out.lastAttemptUtc == st.lastAttemptUtc);
    }

    // Id ida/vuelta "own".
    {
        fetchgate::State st;
        st.lastAttemptUtc = 1793349002.0;
        st.lastCurl = 28;
        st.blockedBy = "own";
        fetchstate::save(sp, "celestrak.stations", st);
        fetchgate::State out;
        fetchstate::load(sp, "celestrak.stations", out);
        check_str("own", out.blockedBy, "own");
        check_bool("curl propagado", out.lastCurl == 28);
    }

    // Sidecar antiguo sin clave => default "own".
    {
        std::ofstream f(sp, std::ios::binary|std::ios::trunc);
        f << "# fetch-state v2\n";
        f << "celestrak.amateur.last_attempt=1793349002.0\n";
        f << "celestrak.amateur.last_success=1793349002.0\n";
        f << "celestrak.amateur.blocked_until=" << 1793349002.0 + 7200.0 << '\n';
        f << "celestrak.amateur.last_http=500\n";
        f << "celestrak.amateur.last_curl=0\n";
        f << "celestrak.amateur.retry_fails=0\n";
        f.close();
        fetchgate::State out;
        bool ok = fetchstate::load(sp, "celestrak.amateur", out);
        check_bool("carga antigua OK", ok);
        check_str("antiguo sin clave -> own", out.blockedBy, "own");
    }

    // Valor invalido -> "own".
    {
        std::ofstream f(sp, std::ios::binary|std::ios::trunc);
        f << "# fetch-state v2\n";
        f << "celestrak.amateur.last_attempt=1793349002.0\n";
        f << "celestrak.amateur.blocked_until=1793349002.0\n";
        f << "celestrak.amateur.blocked_by=origin\n"; // invalid
        f << "celestrak.amateur.last_success=0\n";
        f << "celestrak.amateur.last_http=0\n";
        f << "celestrak.amateur.last_curl=0\n";
        f << "celestrak.amateur.retry_fails=0\n";
        f.close();
        fetchgate::State out;
        fetchstate::load(sp, "celestrak.amateur", out);
        check_str("invalido -> own", out.blockedBy, "own");
    }

    // A5: valores corruptos/ambiguos => fallback seguro (no basura parseada).
    {
        std::string tp = fresh();
        std::filesystem::path pp(tp);
        std::filesystem::create_directories(pp.parent_path());
        std::ofstream f(pp, std::ios::binary | std::ios::trunc);
        f << "# fetch-state v2\n";
        f << "k.last_attempt=12abc\n";          // junk suffix
        f << "k.last_success=1junk\n";           // junk suffix
        f << "k.blocked_until=inf\n";            // non-finite
        f << "k.last_http=200ok\n";              // junk suffix
        f << "k.last_curl=0x\n";                 // invalid
        f << "k.retry_fails=9bad\n";             // junk suffix
        f << "k.blocked_by= host \n";           // trimmed edges preserved (valid value)
        f.close();
        fetchgate::State out;
        bool ok = fetchstate::load(pp, "k", out);
        check_bool("A5 corrupt: load no lanza/ok", ok);
        check_bool("junk last_attempt => 0", out.lastAttemptUtc == 0.0);
        check_bool("junk last_success => 0", out.lastSuccessUtc == 0.0);
        check_bool("inf blocked_until => 0", out.blockedUntilUtc == 0.0);
        check_bool("junk last_http => 0", out.lastHttp == 0);
        check_bool("junk last_curl => 0", out.lastCurl == 0);
        check_bool("junk retry_fails => 0", out.retryFails == 0);
        check_str("blocked_by trimmed edges then validated", out.blockedBy, "host");
    }

    // A5: valores numericos con espacio interno NO deben colapsar a numero.
    {
        std::string tp = fresh();
        std::filesystem::path pp(tp);
        std::filesystem::create_directories(pp.parent_path());
        std::ofstream f(pp, std::ios::binary | std::ios::trunc);
        f << "# fetch-state v2\n";
        f << "k.last_http=2 00\n";
        f << "k.retry_fails=1 2\n";
        f << "k.last_attempt=3 .5\n";
        f.close();
        fetchgate::State out;
        fetchstate::load(pp, "k", out);
        check_bool("espacio interno http => 0", out.lastHttp == 0);
        check_bool("espacio interno retry_fails => 0", out.retryFails == 0);
        check_bool("espacio interno last_attempt => 0", out.lastAttemptUtc == 0.0);
    }

    // A5: nan/1e9999 negativos/overflow => fallback.
    {
        std::string tp = fresh();
        std::filesystem::path pp(tp);
        std::filesystem::create_directories(pp.parent_path());
        std::ofstream f(pp, std::ios::binary | std::ios::trunc);
        f << "# fetch-state v2\n";
        f << "k.last_attempt=nan\n";
        f << "k.last_success=-nan\n";
        f << "k.blocked_until=1e999999999999999999999\n";
        f << "k.last_http=99999999999999999999\n";
        f.close();
        fetchgate::State out;
        fetchstate::load(pp, "k", out);
        check_bool("nan last_attempt => 0", out.lastAttemptUtc == 0.0);
        check_bool("-nan last_success => 0", out.lastSuccessUtc == 0.0);
        check_bool("overflow blocked_until => 0", out.blockedUntilUtc == 0.0);
        check_bool("overflow last_http => 0", out.lastHttp == 0);
    }

    // A5: valores validos siguen parseando.
    {
        std::string tp = fresh();
        std::filesystem::path pp(tp);
        std::filesystem::create_directories(pp.parent_path());
        std::ofstream f(pp, std::ios::binary | std::ios::trunc);
        f << "# fetch-state v2\n";
        f << "k.last_attempt=123.5\n";
        f << "k.last_success=100.0\n";
        f << "k.blocked_until=9999\n";
        f << "k.last_http=429\n";
        f << "k.last_curl=28\n";
        f << "k.retry_fails=3\n";
        f << "k.blocked_by=host\n";
        f.close();
        fetchgate::State out;
        bool ok = fetchstate::load(pp, "k", out);
        check_bool("valid load ok", ok);
        check_bool("valid last_attempt", out.lastAttemptUtc == 123.5);
        check_bool("valid last_success", out.lastSuccessUtc == 100.0);
        check_bool("valid blocked_until", out.blockedUntilUtc == 9999.0);
        check_bool("valid last_http", out.lastHttp == 429);
        check_bool("valid last_curl", out.lastCurl == 28);
        check_bool("valid retry_fails", out.retryFails == 3);
        check_str("valid blocked_by", out.blockedBy, "host");
    }

    // B1 residual: saves concurrentes de claves distintas no se pisan
    // (mutex in-process sobre el ciclo lectura-modificacion-escritura).
    {
        std::string tp = fresh();
        std::filesystem::path pp(tp);
        std::filesystem::create_directories(pp.parent_path());
        const int kN = 8;
        std::vector<std::thread> threads;
        threads.reserve(kN);
        for (int i = 0; i < kN; i++) {
            threads.emplace_back([pp, i]() {
                fetchgate::State st;
                st.lastHttp = 300 + i;
                fetchstate::save(pp, "k" + std::to_string(i), st);
            });
        }
        for (auto& t : threads) t.join();
        int found = 0;
        for (int i = 0; i < kN; i++) {
            fetchgate::State out;
            if (fetchstate::load(pp, "k" + std::to_string(i), out) &&
                out.lastHttp == 300 + i)
                found++;
        }
        check_bool("8 saves concurrentes conservan las 8 claves", found == kN);
    }

    std::printf("\n%d OK, %d FAIL\n", g_ok, g_fail);
    std::filesystem::remove_all(sp.parent_path());
    return g_fail == 0 ? 0 : 1;
}
