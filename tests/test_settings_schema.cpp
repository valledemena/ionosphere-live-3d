// =============================================================================
// test_settings_schema - M-10c/d: esquema tipado de settings.cfg.
//
// Modulo PURO (Utils/SettingsSchema.h), sin App, GL ni red. Criterio:
// - tabla sin claves duplicadas y ordenada (busqueda y revision estables);
// - coerce() reproduce EXACTAMENTE la normalizacion actual por tipo:
//     Bool: clB(v) = (v != 0)      Int: (int)v = trunc(v)
//     Float: clamp(v, lo, hi) si hay rango literal
//   y solo añade motivo cuando el valor es raro (normal no genera aviso);
// - find() es exacto (case-sensitive) y no inventa claves.
// El "no cambia comportamiento" se apoya en que clamp(clamp(x)) = clamp(x) y
// trunc(trunc(x)) = trunc(x): el branch vuelve a aplicar su misma operacion.
// =============================================================================
#include "Utils/SettingsSchema.h"

#include <cstdio>
#include <string>

static int g_ok = 0, g_fail = 0;
static void check_bool(const char* what, bool cond) {
    (cond ? g_ok : g_fail)++;
    std::printf("[%s] %s\n", cond ? "OK" : "FAIL", what);
}

int main() {
    using namespace schemastg;

    check_bool("hay entradas", kSpecCount > 0);

    bool sorted = true, unique = true, rangeSane = true;
    for (std::size_t i = 0; i < kSpecCount; i++) {
        if (i > 0) {
            const std::string prev(kSpecs[i - 1].key), cur(kSpecs[i].key);
            if (!(prev < cur)) sorted = false;
            if (prev == cur) unique = false;
        }
        if (kSpecs[i].lo > kSpecs[i].hi) rangeSane = false;
    }
    check_bool("tabla ordenada", sorted);
    check_bool("tabla sin duplicados", unique);
    check_bool("rangos saneados (lo <= hi)", rangeSane);

    check_bool("find clave conocida", find("bloomEnabled") != nullptr);
    check_bool("find desconocida = nullptr", find("noExiste") == nullptr);
    check_bool("find es case-sensitive", find("BloomEnabled") == nullptr);

    bool boolOk = true, intOk = true, floatOk = true;
    for (std::size_t i = 0; i < kSpecCount; i++) {
        const Spec& s = kSpecs[i];
        std::string why;
        if (s.type == Type::Bool) {
            if (coerce(s, 0.0, why) != 0.0 || !why.empty()) boolOk = false;
            why.clear();
            if (coerce(s, 1.0, why) != 1.0 || !why.empty()) boolOk = false;
            why.clear();
            if (coerce(s, 2.0, why) != 1.0 || why.empty()) boolOk = false;
            why.clear();
            if (coerce(s, -0.5, why) != 1.0 || why.empty()) boolOk = false;
        } else if (s.type == Type::Int) {
            why.clear();
            if (coerce(s, 3.0, why) != 3.0 || !why.empty()) intOk = false;
            why.clear();
            if (coerce(s, 2.7, why) != 2.0 || why.empty()) intOk = false;
            why.clear();
            if (coerce(s, -1.5, why) != -1.0 || why.empty()) intOk = false;
        } else {  // Float
            why.clear();
            const double mid = hasRange(s) ? 0.5 * (s.lo + s.hi) : 1.25;
            if (coerce(s, mid, why) != mid || !why.empty()) floatOk = false;
            if (hasRange(s)) {
                why.clear();
                if (coerce(s, s.lo - 10.0, why) != s.lo || why.empty()) floatOk = false;
                why.clear();
                if (coerce(s, s.hi + 10.0, why) != s.hi || why.empty()) floatOk = false;
            }
        }
    }
    check_bool("Bool: 0/1 exacto sin aviso, raros normaliza y avisa", boolOk);
    check_bool("Int: exacto sin aviso, fraccionario trunca y avisa", intOk);
    check_bool("Float: dentro del rango intacto, fuera clamp y avisa", floatOk);

    // Paridad exacta con clB(v) = (v != 0.0).
    bool clbOk = true;
    for (double v : {0.0, 1.0, 2.0, -3.0, 1e300}) {
        std::string why;
        const double want = (v != 0.0) ? 1.0 : 0.0;
        if (coerce(Spec{"x", Type::Bool, 0.0, 0.0}, v, why) != want) clbOk = false;
    }
    check_bool("Bool coerce == clB(v) (paridad exacta)", clbOk);

    std::printf("\n%d OK, %d FAIL\n", g_ok, g_fail);
    return g_fail == 0 ? 0 : 1;
}
