#pragma once
// =============================================================================
// WindFreshness: estado honesto del viento solar. Puro, sin GL.
// DW.60-S8: una sola época efectiva para muestreo y edad; en replay la
// edad se mide contra replayEpoch, nunca contra el reloj de pared.
// =============================================================================
namespace wind {

enum class Status { NoData, Fresh, Stale };

struct State {
    Status status = Status::NoData;
    double ageSec = 0.0;
};

inline constexpr double kMaxAgeSec = 1800.0;   // 30 min, fijado antes de medir

inline State windStatus(double nowEpoch, double lastEpoch,
                        double maxAgeSec = kMaxAgeSec) {
    State s;
    if (!(nowEpoch > 0.0) || !(lastEpoch > 0.0)) return s;
    if (nowEpoch < lastEpoch) {           // reloj atras: anomalia declarada
        s.status = Status::Stale;
        s.ageSec = 0.0;
        return s;
    }
    s.ageSec = nowEpoch - lastEpoch;
    s.status = (s.ageSec <= maxAgeSec) ? Status::Fresh : Status::Stale;
    return s;
}

inline const char* statusLabel(Status s) {
    return s == Status::Fresh ? "fresh" : (s == Status::Stale ? "stale" : "sin dato");
}

}  // namespace wind
