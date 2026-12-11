// =============================================================================
// test_tec_history_plan - T-4 (bug hunt 2026-12-10): el dedup 240 s + ring
// insert-sorted de App::pushHistoryFrame solo se ejercitaba indirectamente.
// Aqui se pinea la funcion pura techist::planHistoryInsert con el mismo
// contrato que aplica App (insertar en insertPos, descartar [0] si evict).
// Logica pura: sin GL, sin red, sin ficheros.
// =============================================================================
#include "Data/TecHistoryPlan.h"

#include <cstdio>
#include <vector>

static int g_failures = 0;
static int g_checks = 0;

static void expectTrue(const char* what, bool cond) {
    ++g_checks;
    if (!cond) ++g_failures;
    std::printf("  %-60s [%s]\n", what, cond ? "OK" : "FAIL");
}

struct E {
    double timestamp;
};

// Aplica el plan igual que App::pushHistoryFrame (insert-then-erase [0]).
static bool applyPlan(std::vector<E>& hist, double ts, int cap) {
    const techist::Plan p = techist::planHistoryInsert(hist, ts, cap);
    if (p.skip) return false;
    hist.insert(hist.begin() + p.insertPos, E{ts});
    if (p.evict) hist.erase(hist.begin());
    return true;
}

int main() {
    std::printf("== test_tec_history_plan (T-4)\n");

    // --- 1. Historico vacio: inserta en 0, sin evict ---
    {
        std::vector<E> h;
        const techist::Plan p = techist::planHistoryInsert(h, 1000.0, 432);
        expectTrue("vacio: insertPos 0", p.insertPos == 0);
        expectTrue("vacio: no skip ni evict", !p.skip && !p.evict);
    }

    // --- 2. Dedup ~4 min (240 s, estricto) ---
    {
        std::vector<E> h = {{1000.0}};
        expectTrue("dedup: |ts-1000| = 100 => skip",
                   techist::planHistoryInsert(h, 1100.0).skip);
        expectTrue("dedup: mismo timestamp => skip",
                   techist::planHistoryInsert(h, 1000.0).skip);
        expectTrue("dedup: |ts-1000| = 239.9 => skip",
                   techist::planHistoryInsert(h, 1239.9).skip);
        expectTrue("dedup: |ts-1000| = 240 exacto => NO skip (borde estricto)",
                   !techist::planHistoryInsert(h, 1240.0).skip);
        expectTrue("dedup: 150 s antes tambien deduplica (valor absoluto)",
                   techist::planHistoryInsert(h, 850.0).skip);
    }

    // --- 3. Insercion ordenada ascendente ---
    {
        std::vector<E> h = {{1000.0}, {2000.0}};
        expectTrue("orden: ts 1500 => insertPos 1",
                   techist::planHistoryInsert(h, 1500.0).insertPos == 1);
        expectTrue("orden: ts 500 => insertPos 0",
                   techist::planHistoryInsert(h, 500.0).insertPos == 0);
        expectTrue("orden: ts 2500 => insertPos 2 (al final)",
                   techist::planHistoryInsert(h, 2500.0).insertPos == 2);
        std::vector<E> h2;
        expectTrue("orden: historico vacio => insertPos 0",
                   techist::planHistoryInsert(h2, 42.0).insertPos == 0);
    }

    // --- 4. Cap: se descarta el mas viejo tras insertar ---
    {
        std::vector<E> h = {{1000.0}, {2000.0}, {3000.0}};
        const techist::Plan p = techist::planHistoryInsert(h, 3400.0, 3);
        expectTrue("cap 3 lleno + nuevo reciente => evict en [0]",
                   p.evict && !p.skip);
        expectTrue("cap 3 lleno + nuevo reciente => evictTs = 1000",
                   p.evictTs == 1000.0);
        expectTrue("cap 3 lleno + nuevo reciente => insertPos 3",
                   p.insertPos == 3);

        const techist::Plan pOld = techist::planHistoryInsert(h, 700.0, 3);
        expectTrue("cap 3 lleno + frame mas viejo => insertPos 0",
                   pOld.insertPos == 0);
        expectTrue("cap 3 lleno + frame mas viejo => evictTs = el nuevo (700)",
                   pOld.evict && pOld.evictTs == 700.0);

        std::vector<E> h2 = {{1000.0}, {2000.0}};
        expectTrue("cap 3 con 2 entradas => NO evict",
                   !techist::planHistoryInsert(h2, 2500.0, 3).evict);
        std::vector<E> h3 = {{1000.0}, {2000.0}, {3000.0}};
        expectTrue("cap 4 con 3 entradas => NO evict",
                   !techist::planHistoryInsert(h3, 3400.0, 4).evict);
        expectTrue("cap 0 => sin cap (no evict con 3 entradas)",
                   !techist::planHistoryInsert(h3, 3400.0, 0).evict);
    }

    // --- 5. Anillo real: 600 frames cada 10 min, cap 432 (72 h) ---
    {
        std::vector<E> h;
        bool sane = true;
        for (int k = 0; k < 600; ++k) {
            const double ts = 600.0 * k;  // 10 min
            if (!applyPlan(h, ts, 432)) sane = false;  // 600 s > 240 s: nunca dedup
            if (h.size() > 432) sane = false;
        }
        expectTrue("anillo: 600 frames con cap 432 => tamano final 432",
                   sane && h.size() == 432);
        expectTrue("anillo: estrictamente ascendente",
                   [&] {
                       for (size_t i = 1; i < h.size(); ++i)
                           if (!(h[i - 1].timestamp < h[i].timestamp)) return false;
                       return true;
                   }());
        expectTrue("anillo: conserva los 432 mas recientes ([168000..359400])",
                   h.front().timestamp == 600.0 * (600 - 432) &&
                   h.back().timestamp == 600.0 * 599);
        expectTrue("anillo: ventana de 72 h (431 intervalos de 10 min)",
                   h.back().timestamp - h.front().timestamp == 600.0 * 431);
    }

    // --- 6. Frame fuera de orden dentro del rango (replay desordenado) ---
    {
        std::vector<E> h = {{1000.0}, {2000.0}, {3000.0}};
        expectTrue("fuera de orden: ts 1600 => insertPos 1",
                   techist::planHistoryInsert(h, 1600.0).insertPos == 1);
        expectTrue("fuera de orden: ts 2600 => insertPos 2",
                   techist::planHistoryInsert(h, 2600.0).insertPos == 2);
        expectTrue("fuera de orden: ts 400 => insertPos 0",
                   techist::planHistoryInsert(h, 400.0).insertPos == 0);
    }

    std::printf("%d checks, %d fallos\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
