# PLAN DE ACCI?N (vivo) ? revisi?n completa 2026-12-07

## Estado
- Fase: lote A/B/C (parcial) ejecutado y mergeado en `origin/master` (hasta #117 / `04370df`, 2026-12-08).
- Fuente: `whiteboard/review_synthesis_20261207.md`
- PRs mergeados: #111 A5, #112 A6, #113 A2, #114 A3, #115 A1, #116 C2, #117 B2, #118 B1, #119 B3 (CI verde; #118 y #117 requirieron rebase por conflictos esperados).

## Lotes ejecutables (priorizados)

### Lote A ? P1 seguridad/correctitud (primero)
- [ ] A1 GL shutdown/teardown: destruir todos los recursos GL con contexto vivo; FBOs con `destroy()`; evitar `glDelete` tras `glfwTerminate`; `delete impl` al final. (R1/R3)
- [ ] A2 Aurora invalid/stale: limpiar `curtainCount_/activeCells_/VBO` en grid inv?lido/vac?o; App no dejar stale; reset adapter en fallo/parse inv?lido. (R2/R4)
- [ ] A3 `stepTf()` NaN/inf/Shue guards + parity CPU/TF en casos borde. (R4)
- [ ] A4 `transportToFoot()` validar pertenencia de `pEntrySm` a dipolo / marcar NO MEDIBLE cuando no aplica. **Requiere prereg+V/A+GO (toca DW.74 f?sico/D6).** (R4)
- [ ] A5 `FetchState` parse estricto (`toNum/toInt`, full-consume, finite, range, no strip interno) + tests corrupci?n. (R2)
- [ ] A6 `TecCache` epoch finito/no-futuro + rename replace cross-platform Windows. (R2)
  Criterio V/A: repro antes/despu?s; ctest/TSAN verde; sin PASS f?sico/global.

### Lote B ? Robustez datos/cache
- [ ] B1 `FetchState::save` atomicidad/concurrencia (tmp ?nico, lock/replace seguro). (R2)
- [ ] B2 `AuroraAdapter::parseOvation` n?mero v?lido/finite/`n_valid`/timestamp saneado. (R2)
- [ ] B3 `FetchGate` casos borde 429/Retry-After (tests). (R2)

### Lote C ? Render/GL lifecycle/perf
- [ ] C1 `Framebuffer::initMsaa` validar `resolveFbo`. (R3)
- [ ] C2 `Shader::loadFromSource` cleanup en fallo parcial. (R3)
- [ ] C3 `SolarWindRiver` init/destroy TF checks/guards uniformes. (R3)
- [ ] C4 Magnetosphere rebuild/dup-segment reserve (perf/correctitud menor). (R3/R4)

### Lote D ? Geoespacio/DW (solo prereg+GO)
- [ ] D1 Criterio estricto latitud/cola o mapeo transporte alternativo (D6). **NO tocar sin prereg nuevo + criterio V/A independiente.**
- [ ] D2 Contrato marcos SM/Tierra/sun/rot/m dipolo (documentar + test). 
- [ ] D3 `AuroraCurtains` eje dipolo consistente (`dipoleAxisEngine2025`) con prereg visual/modelo.

### Lote E ? UI/docs/drift
- [x] E1 Docs/HANDOFF drift (DW.74-87/DF, SKIP 77=NO MEDIBLE, conteos ctest). (R6)
  - Resultado 2026-12-09: HANDOFF_ACTIVE/HANDOFF_LOG actualizados por IMPLEMENTADOR. Los conteos `86/86` restantes estan SOLO en preregs historicos (`docs/DW.81/82/83/86-*`), que no se reescriben (registro de lo que era cierto entonces; DW.86 ya dice "o el conteo vigente"). `SKIP 77 = NO MEDIBLE` ya esta en CMake/tests. **NO-OP de codigo**; no hay PR.
- [x] E2 Confirmar/definir command surface runtime o eliminar expectativa en docs. (R5)
  - Resultado 2026-12-09: **confirmado que NO existe** command surface runtime (solo hotkeys + `settings.cfg` al arrancar; grep en `App.cpp`/`main.cpp`). Los docs (README/docs) **no prometen** una, asi que no hay expectativa que eliminar: **NO-OP de codigo/docs**. Si se quisiera consola `get/set`, seria feature nueva grande, no un fix.
- [ ] E3 `saveSettings` throttle/flush en cambios cr?ticos (opcional). (R5)

## Matriz de seguimiento
| ID | Sev | Lote | Hallazgo | Evidencia (resumen) | Owner | Estado | PR |
|----|-----|------|----------|----------------------|-------|--------|----|
| A1 | P1 | A | Shutdown GL/FBO con contexto vivo | App.cpp shutdown + Framebuffer.h + destructores SWR/Aurora | IMPLEMENTADOR | MERGED | #115 |
| A2 | P1 | A | Aurora stale/invalid no limpia | AuroraCurtains.cpp + App.cpp + AuroraAdapter.cpp | IMPLEMENTADOR | MERGED | #113 |
| A3 | P1 | A | stepTf sin guards NaN/inf/Shue | SolarWindRiver.cpp stepTf + ShueMath | IMPLEMENTADOR | MERGED | #114 |
| A4 | P1 | A | transportToFoot no valida pEntrySm en dipolo (D6) | SolarWindTransport.h + DW.74-DF | TBD | LIMITACION DECLARADA (decision usuario (c) 2026-12-09) | - |
| A5 | P1 | A | FetchState parse corrupto | FetchState.cpp/h | IMPLEMENTADOR | MERGED | #111 |
| A6 | P1 | A | TecCache epoch/rename Windows | TecCache.cpp | IMPLEMENTADOR | MERGED | #112 |
| B1 | P2 | B | FetchState save race/tmp | FetchState.cpp | IMPLEMENTADOR | MERGED (tmp/cleanup/replace); residual RMW lock pendiente | #118 |
| B2 | P2 | B | AuroraAdapter parseOvation finite/n_valid | AuroraAdapter.cpp | IMPLEMENTADOR | MERGED | #117 |
| B3 | P2 | B | FetchGate 429/Retry-After edge tests | tests/test_fetch_gate.cpp | IMPLEMENTADOR | MERGED | #119 |
| C1 | P2 | C | resolveFbo no check | Framebuffer.h | IMPLEMENTADOR | NO APLICA (ya validado en origin/master) | - |
| C2 | P2 | C | Shader leak compile parcial | Render/Shader.cpp | IMPLEMENTADOR | MERGED | #116 |
| D1 | P1 | D | D6 pies altos / criterio estricto | DW.74-DF + transport | TBD | LIMITACION DECLARADA (decision usuario (c) 2026-12-09) | - |

## Decisiones GO/NO-GO
- Ning?n fix DW.74 f?sico (transporte/captura) sin prereg + criterio V/A independiente.
- Ning?n PASS global/f?sico/visual sin evidencia reproducible.
- Revalidar hallazgos sobre `origin/master` limpio antes de cada PR (worktree local est? sucio/behind).
