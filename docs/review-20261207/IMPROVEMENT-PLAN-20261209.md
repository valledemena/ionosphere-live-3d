# Plan de mejoras - ionosphere-live-3d (2026-12-09)

Base examinada: `origin/master = e850321` (worktree limpio). Medido: src ~35.700 LOC
en 207 ficheros (App.cpp 7.400), 97 tests, 98 ctest (1 skip NO MEDIBLE), 21 shaders,
23 adaptadores de datos, CI Ubuntu ctest+TSAN. Sin PASS fisico/visual/global.

Prioridad: P1 = alto valor/bajo riesgo; P2 = valor medio; P3 = condicionado o grande.

## Fase 1 - Docs, CI y robustez de datos (P1, esfuerzo S-M)

| ID | Mejora | Por que | V/A |
|----|--------|---------|-----|
| IMP-1 | Actualizar `README.md`: linea de estado vigente (`master=e331654, ctest 76/76` es del 2026-11-30; hoy `e850321`, 98 tests). Mejor: quitar numeros y apuntar a HANDOFF_ACTIVE | Drift real confirmado | Doc-only; grep sin conteos viejos |
| IMP-2 | Job CI Windows (MSYS2/UCRT64): cmake+ninja+ctest | CI actual es Linux; rutas Windows (rename/replace, paths) solo se validan a mano. A6/B1r tocaron codigo Windows-only | CI verde en PR; sin cambio funcional |
| IMP-3 | Auditoria de atomicidad de caches de datos restantes (`Kc2gAdapter`, `IrtamCoeffCache`, `GloTec`, `TecCache::saveFrame`) buscando RMW sin lock como B1 | FetchState ya se corrigio; otros caches pueden tener la misma carrera hilos/precarga | Tests existentes + test de concurrencia por cache si aplica |

## Fase 2 - Descomponer App.cpp (P1 estructural, esfuerzo L, por pasos)

| ID | Mejora | Por que | V/A |
|----|--------|---------|-----|
| IMP-4a | Extraer settings I/O a `src/App/AppSettings.cpp` (load/save/serialize) | App.cpp 7.400 lineas: acoplamiento y revision dificil | Build + ctest completo; sin cambio de comportamiento |
| IMP-4b | Extraer init/shutdown GL a `AppLifecycle.cpp` | Lifecycle GL/hilos es el mayor riesgo de crash | Build + ctest completo; sin cambio |
| IMP-4c | Extraer bucle principal a `AppLoop.cpp` | Reduce el monolito restante | Build + ctest completo |

Regla: cada paso es un PR independiente, sin cambios de comportamiento; si un paso no
baja lineas netas o complica, se descarta.

## Fase 3 - Medicion y rendimiento (P2-P3)

| ID | Mejora | Por que | V/A |
|----|--------|---------|-----|
| IMP-5 | Tests GL headless en CI (xvfb + Mesa llvmpipe) para `p4b_visual`/smokes donde sea posible; declarar explicitamente los que sigan NO MEDIBLE | Hoy muchos GL son SKIP 77 | ctest en CI; medir cuantos SKIP pasan a PASS real |
| IMP-6 | Instrumentacion de frame-time por etapa (UI, sim, capas, swap) | El gate de coste es NO MEDIBLE (swap ~64 ms domina) | Medir antes/despues; sin cambio visual |
| IMP-7 | Magnetosphere: rebuild por secciones con dirty flags en vez de completo | Rebuild completo por frame sucio | Contadores + build; flag OFF por defecto |

## Condicionado (no hacer sin decision)

- **DW.74 fisico (A4/D1)**: limitacion declarada (decision usuario (c), 2026-12-09). Solo se retoma con criterio fisico nuevo + prereg + GO.
- **Android companion** (`ionosphere-live-3d-android`): track propio, no examinado aqui.
- **Command surface / consola**: confirmado NO-OP (no existe y docs no la prometen); solo seria feature nueva, no fix.

## Recomendacion de arranque

IMP-1 + IMP-2 (documentacion y CI Windows) primero: barato, medible y reduce el riesgo
de que los fixes Windows-only de esta revision regresen sin que CI lo note. Despues
IMP-4a en pasos.

## IMP-3 - auditoria de atomicidad (2026-12-09)

Corregido en IMP-3a (MERGED #126, `origin/master 03059da`; helper `src/Utils/AtomicWrite.h` + test, tambien en el job Windows):
- `IrtamCoeffCache::writeFileAtomic` (via `IrtamCoeffAdapter::saveBucket`): tmp fijo + rename sin replace.
- `IrtamCache::writeFileAtomic` (saveGif; hoy solo lo usan tests): idem.
- `Kc2gCache::saveFrame` (via `Kc2gAdapter`): idem.

Pendiente de corregir (IMP-3b/c), mismo patron:
- tmp fijo + rename: `AeAdapter`, `FlareAdapter`, `RbeAdapter`, `VoyagerAdapter`, `TleAdapter`.
- escrituras directas no atomicas: `SdoImageAdapter` (jpg+utc), `SolImageAdapter`, `EsaAdapter`, `DataManager` (destPath).
- Ya correctos: `FetchState` (mutex + tmp unico + MoveFileExW, #120), `TecCache` (tmp unico + replace, #112), `settings::atomicWriteText` (test `settings_atomic`).


## Estado de ejecucion (2026-12-09, cierre)

- **IMP-1 MERGED (#125)**: README sin conteos duplicados.
- **IMP-2 MERGED (#125)**: job CI Windows (MSYS2 UCRT64) operativo.
- **IMP-3 MERGED (#126/#127/#128)**: helper `AtomicWrite.h` + caches y escrituras directas.
- **IMP-4 MERGED (#129/#130/#131)**: `AppImpl.h`, `AppSettings.cpp`, `AppLifecycle.cpp`, `AppLoop.cpp`; `App.cpp` ~7400 -> ~4100 lineas (medido 4078), ctest 99/99 en cada paso.
- **IMP-5 NO-OP verificado**: en CI Ubuntu solo se salta `ebro_parse` (fixtures SAO ausentes); los tests GL ya corren headless (Xvfb+Mesa). No hay SKIP 77 de GL que convertir.
- **IMP-6 / IMP-7 DIFERIDOS (decision)**: ya existe medidor FPS y el rebuild de Magnetosphere solo ocurre cuando cambia la clave; el coste de complejidad supera el beneficio esperado. Se harian solo con una necesidad medida concreta.
- Base final: `origin/master = 67cb5f3`.
