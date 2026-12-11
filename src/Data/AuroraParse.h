#pragma once
// T-3 (bug hunt 2026-12-10): parseOvation extraido a funcion libre PURE,
// testable sin red/curl. AuroraAdapter::parseOvation delega aqui.
// Mismo comportamiento que el metodo historico: grid queda valid=false y
// err con el motivo si el payload no es parseable; timestamp con fallback
// al utc del fetch si "Forecast Time" falta o es malformado.
#include <string>

#include "Ionosphere/GridLayer.h"  // GridData

namespace auroraparse {

bool parseOvation(const std::string& json, double utc, int gridW, int gridH,
                  GridData& grid, std::string& err);

// P3-4 (bug hunt 2026-12-10): timestamp ISO-8601 "YYYY-MM-DDTHH:MM:SS" (o con
// espacio, formato SWPC real) -> epoch UTC. Devuelve 0.0 si el texto esta
// malformado o fuera de calendario: dia inexistente para su mes (2025-02-29,
// 2026-04-31), mes/hora/min/seg fuera de rango, y S == 60 (segundo bisiesto,
// que sumaba un minuto en silencio). El adapter cae al utc del fetch con 0.0.
double isoToEpoch(const std::string& t);

// P3-3 (bug hunt 2026-12-10): resumen de UNA pasada sobre el grid. Antes el
// adapter calculaba min/max por fetch solo para un printf y mantenia un
// vector "hits" (gridW*gridH enteros, ~20 KB por fetch) que no se leia;
// "hits" se elimino en T-3. Ahora el resumen es puro, sin allocaciones, y se
// usa como metrica de cobertura: celdas con aurora > 0.
struct GridStats {
    float minValue = 0.0f;   // 0 si el grid esta vacio
    float maxValue = 0.0f;   // 0 si el grid esta vacio
    int nonZeroCells = 0;    // cobertura: celdas con probabilidad > 0
    int cells = 0;           // celdas totales del grid
};

GridStats gridStats(const GridData& grid);

}  // namespace auroraparse
