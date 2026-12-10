// =============================================================================
// test_tour - TOUR v2: guion declarativo (src/Utils/Tour.h).
//
// Logica pura: sin GL ni red. Criterio:
// - guion bien formado: 24 paradas, 120 s, ids unicos, textos ES/EN y
//   duraciones validas, camara dentro de los limites de App::run;
// - cada linea de `apply` usa una clave conocida del esquema tipado
//   (schemastg::find != nullptr): el tour no escribe claves inventadas;
// - eval(): indice monotono, poses continuas (sin saltos), pose inicial
//   declarada y estado done al final.
// =============================================================================
#include "Utils/Tour.h"

#include "Utils/SettingsSchema.h"

#include <cmath>
#include <cstdio>
#include <set>
#include <string>

static int g_ok = 0, g_fail = 0;
static void check_bool(const char* what, bool cond) {
    (cond ? g_ok : g_fail)++;
    std::printf("[%s] %s\n", cond ? "OK" : "FAIL", what);
}

int main() {
    check_bool("25 paradas", tour::count() == 25);
    check_bool("~2 min en total (100-130 s)",
               tour::total() >= 100.0f && tour::total() <= 130.0f);
    {
        const std::string reset = tour::initialReset();
        check_bool("reset inicial apaga todo",
                   reset.find("auroraVisible 0") != std::string::npos &&
                   reset.find("satellitesVisible 0") != std::string::npos &&
                   reset.find("volumeVisible 0") != std::string::npos &&
                   reset.find("magnetosphereFieldLineV2 0") != std::string::npos);
        check_bool("splitLines parte el reset", tour::splitLines(tour::initialReset()).size() > 30);
    }
    {
        // La secuencia de aurora (N, S, cortinas, ambas) va antes de HF.
        int hf = -1, lastAurora = -1;
        for (int i = 0; i < tour::count(); i++) {
            const std::string id = tour::stop(i).id;
            if (id == "hf") hf = i;
            if (id.rfind("aurora", 0) == 0 || id == "curtains") lastAurora = i;
        }
        check_bool("HF despues de la secuencia de auroras",
                   hf > lastAurora && lastAurora >= 0);
    }
    {
        int rf = -1, va = -1;
        for (int i = 0; i < tour::count(); i++) {
            const std::string id = tour::stop(i).id;
            if (id == "refshells") rf = i;
            if (id == "vanallen") va = i;
        }
        check_bool("rejillas antes que Van Allen", rf >= 0 && va == rf + 1);
    }
    {
        int tec = -1, vol = -1, iso = -1;
        for (int i = 0; i < tour::count(); i++) {
            const std::string id = tour::stop(i).id;
            if (id == "tec") tec = i;
            if (id == "volume") vol = i;
            if (id == "isobands") iso = i;
        }
        check_bool("tras TEC: densidad volumetrica y luego iso-bandas",
                   tec >= 0 && vol == tec + 1 && iso == tec + 2);
    }
    {
        const int n = tour::count();
        check_bool("orden final: satelites, rio, magnetopausa, funnel, lineas, vista global, cierre",
                   std::string(tour::stop(n - 7).id) == "satellites" &&
                   std::string(tour::stop(n - 6).id) == "river" &&
                   std::string(tour::stop(n - 5).id) == "magnetopause" &&
                   std::string(tour::stop(n - 4).id) == "funnel" &&
                   std::string(tour::stop(n - 3).id) == "fieldlinev2" &&
                   std::string(tour::stop(n - 2).id) == "overview" &&
                   std::string(tour::stop(n - 1).id) == "close");
    }

    bool idsUnique = true, textsOk = true, camOk = true, durOk = true;
    bool keysOk = true, appliesOk = true;
    std::string badKey;
    for (int i = 0; i < tour::count(); i++) {
        const tour::Stop& s = tour::stop(i);
        if (!s.id || !*s.id) idsUnique = false;
        for (int j = 0; j < i; j++)
            if (std::string(tour::stop(j).id) == s.id) idsUnique = false;

        if (!s.titleEs || !*s.titleEs || !s.titleEn || !*s.titleEn) textsOk = false;
        if (!s.textEs || !*s.textEs || !s.textEn || !*s.textEn) textsOk = false;
        // El texto explicativo debe estar traducido (un titulo puede coincidir,
        // p.ej. "Greyline").
        if (std::string(s.textEs) == std::string(s.textEn)) textsOk = false;

        if (!(s.dur > 0.0f)) durOk = false;
        if (!(s.rx >= -1.5f && s.rx <= 1.5f)) camOk = false;
        if (!(s.dist >= 1.5f && s.dist <= 200.0f)) camOk = false;

        bool any = s.replay;
        std::string line;
        const std::string apply = s.apply ? s.apply : "";
        // Claves de TEXTO declaradas (se aplican antes de la cadena numerica).
        const std::set<std::string> kTextKeys = {"hfTx", "hfRx"};
        auto flush = [&]() {
            if (line.empty()) return;
            any = true;
            const std::size_t sp = line.find(' ');
            const std::string key = (sp == std::string::npos) ? line : line.substr(0, sp);
            if (sp == std::string::npos ||
                (kTextKeys.count(key) == 0 && schemastg::find(key) == nullptr)) {
                keysOk = false;
                badKey = key;
            }
            line.clear();
        };
        for (char c : apply) {
            if (c == '\n') flush();
            else line.push_back(c);
        }
        flush();
        if (!any) appliesOk = false;
    }
    check_bool("ids unicos", idsUnique);
    check_bool("textos ES/EN completos y distintos", textsOk);
    check_bool("duraciones > 0", durOk);
    check_bool("camara dentro de limites", camOk);
    check_bool("todas las paradas aplican algo o activan replay", appliesOk);
    if (!keysOk) std::printf("  clave desconocida en el guion: %s\n", badKey.c_str());
    check_bool("todas las claves de apply existen en el esquema", keysOk);

    // Pose inicial declarada.
    float rx0, ry0, d0;
    tour::startPose(rx0, ry0, d0);
    const tour::State s0 = tour::eval(0.0f);
    check_bool("t=0 empieza en la pose inicial",
               s0.index == 0 && s0.rx == rx0 && s0.ry == ry0 && s0.dist == d0);

    // Continuidad: paso fino sin saltos de indice hacia atras ni de pose.
    bool monotone = true, continuous = true;
    int lastIdx = 0;
    tour::State prev = tour::eval(0.0f);
    for (float t = 0.05f; t <= tour::total() + 1.0f; t += 0.05f) {
        const tour::State st = tour::eval(t);
        if (st.index < lastIdx) monotone = false;
        lastIdx = st.index;
        // Umbral por muestra (50 ms): un teleport seria > 1 rad o > 5 RE.
        if (std::fabs(st.rx - prev.rx) > 0.1f || std::fabs(st.ry - prev.ry) > 0.1f ||
            std::fabs(st.dist - prev.dist) > 1.0f)
            continuous = false;
        prev = st;
    }
    check_bool("indice monotono", monotone);
    check_bool("poses continuas (sin saltos)", continuous);

    const tour::State end = tour::eval(tour::total() + 1.0f);
    check_bool("done al final", end.done);
    check_bool("done termina en la ultima parada", end.index == tour::count() - 1);

    std::printf("\n%d OK, %d FAIL\n", g_ok, g_fail);
    return g_fail == 0 ? 0 : 1;
}
