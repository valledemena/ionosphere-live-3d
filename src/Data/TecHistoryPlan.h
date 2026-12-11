#pragma once
// T-4 (bug hunt 2026-12-10): logica pura del anillo de historico TEC.
// Extraida de App::pushHistoryFrame: dedup ~4 min, insercion ordenada por
// timestamp y cap con descarte del mas viejo. Sin App, sin GL, sin mutex; el
// llamador aplica el plan bajo su propio lock (la E/S sigue fuera, DW.38).
#include <cmath>
#include <cstddef>
#include <vector>

namespace techist {

inline constexpr double kDedupSec = 240.0;  // dedup ~4 min del historico

struct Plan {
    bool skip = false;          // ya hay un frame a menos de kDedupSec: no insertar
    std::size_t insertPos = 0;  // posicion ascendente donde va el nuevo frame
    bool evict = false;         // tras insertar se supera el cap: descartar [0]
    double evictTs = 0.0;       // timestamp del frame descartado (para el remove)
};

// hist DEBE estar ordenado ascendentemente por timestamp; el propio plan
// mantiene ese invariante al insertar en insertPos. cap <= 0 = sin cap.
template <class Entry>
inline Plan planHistoryInsert(const std::vector<Entry>& hist, double ts,
                              int cap = 0, double dedupSec = kDedupSec) {
    Plan p;
    for (const auto& e : hist) {
        if (std::fabs((double)e.timestamp - ts) < dedupSec) {
            p.skip = true;
            return p;
        }
    }
    while (p.insertPos < hist.size() &&
           (double)hist[p.insertPos].timestamp < ts) {
        p.insertPos++;
    }
    if (cap > 0 && hist.size() >= (std::size_t)cap) {
        p.evict = true;
        // Tras insertar, el indice 0 es el nuevo frame si insertPos == 0
        // (llega un frame mas viejo que todo el historico: se descarta el
        // nuevo, igual que el insert-then-erase original), o el frame mas
        // viejo ya existente en cualquier otro caso.
        p.evictTs = (p.insertPos == 0) ? ts : (double)hist[0].timestamp;
    }
    return p;
}

}  // namespace techist
