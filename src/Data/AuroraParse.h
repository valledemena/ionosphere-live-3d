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
