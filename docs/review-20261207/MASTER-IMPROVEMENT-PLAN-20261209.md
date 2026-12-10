# Plan maestro de mejoras - ionosphere-live-3d (2026-12-09)

Base: `origin/master = 67cb5f3`. Medido en src: ~35.700 LOC / 207 ficheros,
97 tests (98 ctest, 1 skip NO MEDIBLE), 21 shaders, 23 adaptadores, CI Ubuntu
(ctest + TSAN) y Windows (MSYS2, build + tests de datos).

Filosofia del proyecto (la que se respeta en todo el plan):
- Dato real o vacio, nunca inventado; aproximacion siempre declarada.
- `NO MEDIBLE` no es `PASS`; sin evidencia reproducible no hay PASS.
- Cada slice: preregistro + criterio falsable + V/A + GO; flags OFF por defecto.
- Modelo != medida; no se relaja un criterio para aprobar.
- Estado relevable entre herramientas (handoff) e historial append-only.

Prioridad P0 (desbloquea), P1 (alto valor), P2 (valor medio), P3 (si aplica).
Esfuerzo S/M/L. Todo slice necesita su GO; los P0/P1 se hacen primero.

## Fase 0 - Trazabilidad dentro del repo (P0, S-M)

| ID | Mejora | Por que | V/A |
|----|--------|---------|-----|
| M-1 | Resolver `stash@{0}`: revisar fichero a fichero, archivar o descartar con registro en HANDOFF_LOG | La evidencia no es evidencia si vive en un stash de una maquina | Diff por fichero documentado; `git stash list` sin pendientes |
| M-2 | Commitear HANDOFF_ACTIVE/HANDOFF_LOG actuales y mover `whiteboard/*` de esta sesion a `docs/review-20261207/` (o commitear whiteboard) | Hoy son locales/untracked: otra maquina no puede reconstruir el estado | `git status` limpio; contenido reproducible |
| M-3 | Trackear `scripts/` (handoff.py, glm_notify.py, cross) | AGENTS.md depende de scripts que NO estan en el repo | Un clon nuevo puede ejecutar `handoff.py status` |
| M-4 | Limpieza final de untracked (lista aprobada por usuario: build dirs, .bak, .raw o no) | Ruido que oculta trabajo real | `git status --short` sin basura acordada |

Criterio de parada: un clon limpio en otra maquina puede ejecutar
`handoff.py status` y reconstruir el estado sin depender de esta maquina.

## Fase 1 - Estado legible por maquina (P1, M)

| ID | Mejora | Por que | V/A |
|----|--------|---------|-----|
| M-5 | Esquema `STATUS.yaml`: lista de slices `{id, estado (prereg/open/merged/blocked/noop), criterio, evidencia, pr, bloqueado_por}` | Prosa duplicada en HANDOFF/README/plan = drift (ya ocurrio: README 76/76 vs 98 tests) | Schema + parser testeado |
| M-6 | `handoff.py status` lee `STATUS.yaml` y `check` valida consistencia (PRs mergeados, evidencia existente) | Una sola fuente de estado; el check detecta drift automaticamente | `handoff.py check` falla si STATUS.yaml difiere de HANDOFF_ACTIVE |

## Fase 2 - Medicion honesta (P1-P2, M-L)

| ID | Mejora | Por que | V/A |
|----|--------|---------|-----|
| M-7 | Frame-time por etapa (IMP-6): cronometro en update/render/swap, p50/p95 cada N s, salida por settings key OFF por defecto | El gate de coste de frame es NO MEDIBLE (swap ~64 ms); sin numeros no hay decision de rendimiento | Antes/despues con numeros; sin cambio visual |
| M-8 | Golden images GL en CI (Xvfb + llvmpipe): capturar FBO de fixtures declarados y comparar con tolerancia declarada; los no deterministas se marcan NO MEDIBLE | Los tests GL actuales son smoke (solo "no crash"); el PASS visual no se verifica. Ya hay Xvfb+Mesa funcionando | Diferencia por pixel con umbral preregistrado; 3 runs deterministas |
| M-9 | Windows: probar ctest completo (no solo datos) y documentar que corre/skippea | El CI Windows hoy corre 4 tests; el resto no se ha intentado | Lista medida de pass/skip/fail en Windows |

## Fase 3 - Contratos de datos (P1-P2, M-L)

| ID | Mejora | Por que | V/A |
|----|--------|---------|-----|
| M-10 | Esquema tipado de settings: tabla `{clave, tipo, rango, default}`, validacion centralizada con rechazo explicito (no clamp silencioso); formato de fichero intacto | 100+ claves string ad-hoc en `loadSettings` | test_settings_atomic + tests de claves invalidas; misma semantica para validas |
| M-11 | `Provenance` comun por capa: `{source, epoch, stale, simulated, error}` con getters homogeneos y paneles estandar | Cada capa expone estado a su manera | Test por adaptador: campos poblados en exito/fallo/stale |
| M-12 | Auditoria stale/invalid en TODOS los adaptadores con el criterio de A2 (dato viejo se muestra viejo, no fresco) | A2 solo cubrio aurora; el resto no se audito | Tabla de hallazgos + PRs pequeños con test de regresion |
| M-13 | Fuzzing ligero de parsers (JSON aurora/flare, CSV/TLE, IRTAM) con corpus fijo; opcional libFuzzer en CI | Los parsers comen red hostil; corrupcion silenciosa ya aparecio (A5/B2) | Corpus + crash/timeout = 0; sanitizers en CI |

## Fase 4 - Estructura restante (P2, M-L)

| ID | Mejora | Por que | V/A |
|----|--------|---------|-----|
| M-14 | Terminar `App.cpp` (hoy 4078 lineas; render/UI ~2881): separar paneles UI a `AppUI*.cpp` si baja complejidad neta | Monolito = riesgo de lifecycle y revision | Medir LOC/complejidad antes/despues; ctest 99/99 en cada paso; si no baja, descartar |
| M-15 | IMP-7: Magnetosphere dirty por seccion | Solo si M-7 demuestra coste relevante | Contadores rebuild + frame-time |

## Fase 5 - Deuda documental (P3, S)

| ID | Mejora | Por que | V/A |
|----|--------|---------|-----|
| M-16 | `docs/INDEX.md`: preregs historicos inmutables con estado; corregir conteos viejos solo en docs vigentes | Drift documental ya confirmado | Grep de conteos vigentes; historicos sin tocar |

## Secuencia recomendada

1. **Fase 0** completa (M-1..M-4): sin trazabilidad, el resto no es reproducible.
2. **M-7** (frame-time) y **M-8** (golden GL): convierten NO MEDIBLE en numeros.
3. **M-10/M-11/M-12** (contratos y stale) en slices pequenos.
4. **M-5/M-6** (STATUS.yaml) cuando el estado deje de cambiar tan rapido.
5. **M-14** por ultimo, midiendo que cada paso reduzca complejidad.
6. **M-13/M-16** oportunistas.

## Lo que este plan NO hace

- No toca DW.74 fisico (limitacion declarada; solo con criterio nuevo + prereg + GO).
- No relaja criterios ni convierte SKIP en PASS.
- No activa flags experimentales por defecto.
- No optimiza sin medir.


## Estado de ejecucion (actualizado 2026-12-09)

- **M-1/M-2/M-3/M-4 MERGED (#132)**: evidencia y scripts dentro del repo; stash archivado.
- **M-5/M-6 MERGED (#134)**: `STATUS.json` + validacion en `handoff.py`.
- **M-7 MERGED (#133)**: frame-time por etapa (`frameStats`, OFF por defecto).
- **M-9 en curso (#135)**: ctest completo en Windows. Primer intento: 1 fallo (`hdr_odr`, falta Python) de 99; corregido instalando python en MSYS2 y usando `${Python3_EXECUTABLE}` en el test. Pendiente CI.
- **M-8 MERGED (#139/#140)**: harness + golden llvmpipe; comparacion con tolerancia declarada.
- **M-9 MERGED (#135)**: ctest completo en Windows (4 skips NO MEDIBLE sin GPU, 0 fallos; hdr_odr corregido).
- **M-11a/b MERGED (#143)**: `simulated` en la matriz de proveedores (nunca "ok"); M-11 se apoya en `provstatus` (ya era la provenance comun).
- **M-12a/b MERGED (#144/#145)**: auditoria completa de 23 adaptadores; ESA mock corregida; sin otro bug clase A2.
- **M-13 MERGED (#138)**: fuzzing determinista de parsers.
- **M-14 MERGED (#141)**: `render()` a `AppRender.cpp`.
- **M-16 MERGED (#137)**: `docs/INDEX.md`.
- **M-10**: parcial. Hechos M-10a (avisos de claves desconocidas/duplicadas, #143) y M-10b (parseo numerico estricto de valores, #146). El esquema tipado completo sigue siendo un refactor multi-paso.
- **M-15**: diferido por decision (sin necesidad medida).
