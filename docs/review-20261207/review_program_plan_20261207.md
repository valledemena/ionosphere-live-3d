# PLAN MAESTRO ? Revisi?n completa del programa (2026-12-07)

## Objetivo
Revisar el programa entero (ionosphere-live-3d) con hallazgos verificables: build/tests, arquitectura, runtime, datos, render, UI, docs/operaci?n y deuda/riesgos. No hacer cambios de c?digo durante la revisi?n salvo mediciones/read-only.

## Reglas
- No commits/push/merge. No borrar trabajo ajeno.
- Cada hallazgo debe incluir: archivo/l?nea o comando, evidencia observada, severidad (P0-P3), y recomendaci?n concreta.
- No marcar PASS global/f?sico/visual sin evidencia reproducible.
- Entregar resultado por sesi?n en `whiteboard/review_<rol>_<agente>.md`.

## Roles / sesiones (asignar por sesiones disponibles)
- **R1 Arquitectura/App**: ciclo de vida, flags, wiring, ownership, init/destroy, threading.
- **R2 Datos/Red/Cache**: adapters, fetch/retry/cache, parse, timestamps, manejo de errores.
- **R3 Render/Ionosfera**: capas GL, shaders, buffers, frame lifecycle, performance hazards.
- **R4 Geoespacio/Solar/Cusp**: magnetosphere, solar wind river, cusp, transport, field lines, DW.74/DW.87 chain.
- **R5 UI/Config/Comandos**: paneles, command server/API interna, config, persistencia, UX de flags.
- **R6 Build/Tests/CI/Docs**: CMake, ctest, TSAN/ASAN hints, scripts, docs drift, reproducibilidad.
- **R7 (l?der/s?ntesis)**: consolidar, deduplicar, priorizar, plan de acci?n.

## Checklist detallado

### R1 Arquitectura/App
- Leer `src/main.cpp`, `src/App.h`, `src/App.cpp`.
- Mapear init order, main loop, update/render order, shutdown order.
- Verificar ownership/lifetime de GL resources y adapters.
- Buscar flags defaults OFF/ON y riesgos de activaci?n combinada.
- Comandos: `rg -n "init\(|destroy\(|update\(|render\(" src/App.cpp src/main.cpp`

### R2 Datos/Red/Cache
- Revisar `src/Data/*` (adapters, cache, parse, fetch policy).
- Verificar manejo de fallos de red, timeouts, retries, cache stale/valid, parse errors.
- Revisar rutas de cache y permisos (Windows/Linux).
- Comandos: `rg -n "fetch|retry|timeout|cache|parse|epoch|mtime" src/Data`

### R3 Render/Ionosfera
- Revisar `src/Render/*`, `src/Globe/*`, `src/Ionosphere/*` (excepto foco geoespacio profundo si lo cubre R4).
- Verificar creaci?n/destrucci?n GL, bind/unbind, VAO/VBO lifetimes, blend/depth state leaks.
- Identificar hot paths por frame y allocaciones.
- Comandos: `rg -n "glGen|glDelete|glBind|glBufferData|new |std::vector" src/Render src/Globe src/Ionosphere`

### R4 Geoespacio/Solar/Cusp (DW chain)
- Revisar `src/Ionosphere/MagnetosphereLayer.*`, `SolarWindRiverSim.h`, `SolarWindRiver.*`, `VanAllenBelts.*`, `AuroraCurtains.*`.
- Revisar `src/Utils/SolarWindCusp.h`, `SolarWindTransport.h`, `FieldLineModel.h`, `ShueMath` uso.
- Confirmar estados de flags OFF, coherencia SM/Tierra, y deuda D6 (pies ~77-88?).
- Revisar tests DW.74/DW.87: qu? cubren y qu? no.
- Comandos: `rg -n "cuspMouth|fieldLineV2|mouthFunnel|entrySm|footResult" src tests`

### R5 UI/Config/Comandos
- Revisar `src/UI/*`, comandos en `src/App.cpp`.
- Verificar que toggles reflejan estado real y tooltips no sobre-claim.
- Revisar command surface (`get/set`) y valores inv?lidos/clamps.
- Comandos: `rg -n "Checkbox|SetItemTooltip|emit\(|else if \(k == \"" src/App.cpp src/UI`

### R6 Build/Tests/CI/Docs
- Revisar `CMakeLists.txt`, `tests/`, `scripts/`, `.github/workflows/*`, `docs/`.
- Ejecutar (si viable): `ctest --test-dir <build> -N` o listar tests; verificar gates CI.
- Detectar drift docs/c?digo (flags/nombres/PRs/estado).
- Comandos: `rg -n "add_test|DW\.74|DW\.87|cuspMouth|fieldLineV2" CMakeLists.txt docs tests`

## Formato de entrega por sesi?n
Archivo: `whiteboard/review_<rol>_<agente>.md`

```
# Review <rol> - <agente>
## Alcance
## Hallazgos (ordenados por severidad)
- [P0|P1|P2|P3] <t?tulo>
  - Evidencia:
  - Impacto:
  - Recomendaci?n:
## Cosas verificadas OK
## No verificado / bloqueos
```

## Plan de consolidaci?n (R7)
1. Recoger todos los `review_*.md`.
2. Deduplicar hallazgos y marcar conflictos.
3. Crear `whiteboard/review_synthesis_20261207.md` con: top P0/P1, quick wins, deuda t?cnica, y plan de PRs peque?os.
4. Crear `whiteboard/review_action_plan_20261207.md` con lotes ejecutables (prereg/GO cuando aplique).

## Estado
- Plan creado por sesi?n actual.
- Coordinaci?n por API: PENDIENTE (este entorno no expuso PORT/OPENCODE_SERVER_PASSWORD). Usar comandos de AGENTS.md cuando haya credenciales.
