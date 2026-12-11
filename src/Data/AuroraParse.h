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

}  // namespace auroraparse
