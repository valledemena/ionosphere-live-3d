# S?ntesis CROSS ? Revisi?n completa programa (2026-12-07)

## Fuentes
- Plan: `whiteboard/review_program_plan_20261207.md`
- Entregas: `review_verificador_20261207.md` (R2+R6), `review_worker_20261207.md` (R3+R5), `review_arquitecto_20261207.md` (R1+R4, extra?do de chat; no pudo escribir por Plan mode).
- Coordinaci?n: @IMPLEMENTADOR (ses_ef515a973ffeXydCVmjLVzEjgR). Sin commits/push/merge.

## M?todo / l?mites
- Revisi?n read-only por c?digo/docs/git. No se ejecut? ctest/build/runtime GL en esta s?ntesis (verificador intent? `ctest -N` sobre build hist?rico, no v?lido para origin/master limpio).
- Base de referencia declarada por revisores: `origin/master 20c950be` / `HEAD` local `eb6a7d6` sucio (behind 54). ARQUITECTO cit? ambos cuando difer?an. Hallazgos deben revalidarse sobre worktree limpio de `origin/master` antes de PR.
- Sin PASS global/f?sico/visual.

## Top hallazgos deduplicados (P1 primero)

### P1
1. **Shutdown GL incompleto / destructores tras `glfwTerminate()`** (ARQ R1, WORKER R3) ? CONFIRMADO.
   - Evidencia: `src/App.cpp` shutdown destruye solo parte; luego `glfwDestroyWindow/glfwTerminate` y `delete impl` (destructores GL de `SolarWindRiver`/`AuroraCurtains` etc. pueden correr sin contexto). `Framebuffer` no tiene destructor y `scene/bloom/comp/hist/limb/resolve` no se destruyen en shutdown (`Render/Framebuffer.h`).
   - Impacto: UB/crash-on-exit/leaks GL (driver-dependiente).
   - Fix: destruir todos los recursos GL con contexto vivo (incl. FBOs, swRiver, auroraCurtains, lower/mid/helio/helioProbes), hacer destroy idempotente; `delete impl` solo tras teardown GL.

2. **Aurora stale/invalid: curtains no se limpian en dato inv?lido/vac?o** (ARQ R1/R4, VERIF R2) ? CONFIRMADO.
   - Evidencia: `AuroraCurtains::updateFromGrid()` retorna temprano si grid inv?lido/tama?o inesperado sin limpiar `curtainCount_/activeCells_/VBO` (`Ionosphere/AuroraCurtains.cpp`). `App::consumeBundles()` filtra `au->grid.valid` antes de llamar, as? que el ?ltimo render v?lido persiste. `AuroraAdapter` no resetea `grid_.valid/timestamp/values` en fallo/`n==0` y parsea con `atof` sin finitud/consumo completo; `n` cuenta candidatos no tripletes v?lidos (`Data/AuroraAdapter.cpp`).
   - Impacto: aurora stale dibujada como si fuera dato v?lido; parse puede aceptar `inf/NaN`/corrupci?n.
   - Fix: limpiar estado/VBO cuando inv?lido o vac?o; en App llamar update tambi?n para invalid (o limpiar expl?cito). Endurecer parser (ok+finite+full consume, `n_valid`, reset validity).

3. **`SolarWindRiver::stepTf()` sin guardas NaN/inf/singularidad Shue** (ARQ R4) ? CONFIRMADO.
   - Evidencia: shader TF compute usa `rmp/r` sin `isfinite/clamp/rmp>0`; CPU path (`obstaclePush`) s? tiene guardas. `ShueMath::radius` puede divergir (`theta->pi`).
   - Impacto: con `tfSimulation` ON puede producir NaN/inf y corromper render/sim.
   - Fix: guardas finitas y clamp en TF path + hardening ShueMath/radius; tests CPU/TF parity para casos borde.

4. **`transportToFoot()` no verifica que `pEntrySm` est? sobre la l?nea dipolar** (ARQ R4, D6) ? CONFIRMADO.
   - Evidencia: `Utils/SolarWindTransport.h` construye foot desde L/lambda/phi pero no valida `rE ~= L*cos^2(lambdaE)` ni consistencia de punto de entrada; `measurable` no implica mapeo f?sico v?lido.
   - Impacto: footprints/latitudes pueden ser ?medibles? pero f?sicamente sesgados (coherente con D6: pies ~77?88?, no c?spide ~74?). No PASS f?sico DW.74.
   - Fix: agregar validaci?n/rechazo NO MEDIBLE o proyecci?n expl?cita a l?nea de campo; prereg nuevo si cambia transporte.

5. **`FetchState::toNum/toInt` aceptan corrupci?n (prefijo, no consumo completo, ERANGE/inf/nan, espacios internos)** (VERIF R2) ? CONFIRMADO.
   - Evidencia: `Data/FetchState.cpp` usa `strtod/strtol` con chequeo insuficiente; `parseKeyValue` elimina espacios dentro de valores.
   - Impacto: sidecar cache/gate puede corromperse silenciosamente (blocked_until/retry_fails/timestamps/http/curl).
   - Fix: parse estricto (end==endptr, finito, rango, sin basura), no strip interno de num?ricos; tests de corrupci?n.

6. **`TecCache` fresh/save/frame con epoch no finito/futuro y rename no reemplaza en Windows** (VERIF R2) ? CONFIRMADO.
   - Evidencia: `Data/TecCache.cpp` `isFresh` acepta futuro/NaN raros; `saveFrame` no rechaza NaN/inf; `rename` no replace en Windows.
   - Impacto: cache stale/futuro seleccionable; fallo de actualizaci?n en Windows; tmp hu?rfanos.
   - Fix: validar epoch finito/rango/skew; replace at?mico cross-platform; cleanup tmp.

### P2
- `Framebuffer::initMsaa()` no valida completitud de `resolveFbo` (WORKER).
- `Shader::loadFromSource()` leak en fallo parcial de compilaci?n (WORKER).
- `FetchState::save()` race read-modify-write + tmp compartido + rename no at?mico Windows (VERIF).
- `FetchGate` 429/Retry-After: revisar tests de borde (VERIF, menor).
- Config `saveSettings()` solo en shutdown => p?rdida ante crash (WORKER).
- Superficie de comandos runtime get/set no encontrada en App/main (WORKER R5) ? confirmar intenci?n.
- `AuroraCurtains::fieldAxis_` ad-hoc (NMAX13/z=0) distinto de `dipoleAxisEngine2025` (ARQ) ? inconsistencia de marco/eje.
- Contrato de marcos sun/dipole/rot/SM-Tierra incompleto/mixto entre checkout y origin (ARQ) ? revalidar sobre origin/master limpio.
- Docs drift DW.74/86/87/HANDOFF/ctest counts/SKIP semantics (VERIF/ARQ).

### P3
- `SolarWindRiver` init/destroy TF sin checks/guards uniformes (WORKER).
- Magnetosphere rebuild completo por frame sucio; reserva insuficiente v2/funnel; posible segmento duplicado ?ltimo punto (ARQ).
- State leaks GL hipot?ticos (ARQ/WORKER) ? NO VERIFICADO runtime.
- `test_p4b_visual`/smokes SKIP 77 = NO MEDIBLE, no PASS (VERIF/WORKER).

## Verificado OK (resumen)
- Build/tests recientes reportados en handoff: cadena DW.74-DC/DD/DE/DF + DW.87 mergeada con CI verde en PRs #103-#110 (no reejecutado aqu?).
- DW.74 flags nuevos OFF por defecto; tests determinismo/byte-id/smoke existen (seg?n c?digo/docs revisados).
- `FetchGate` clasifica 200/429/5xx/blocked-until con l?mites; `AuroraAdapter` usa timeout/followlocation/HTTP 200.
- No se observaron checks vacuos `check(true)`/`assert(true)` en revisi?n de VERIF.

## Conflictos / notas
- ARQUITECTO no pudo escribir archivo (Plan mode); @IMPLEMENTADOR extrajo contenido a `review_arquitecto_20261207.md`.
- Base local sucia/behind54: varios hallazgos pueden ya estar mitigados en origin o diferir por cambios locales; revalidar antes de fix.
- DW.74 f?sico: D6 persiste (pies ~77-88?). DF-P1 laxo PASS no es PASS f?sico/global.

## Plan de acci?n recomendado (peque?os PRs, con prereg/GO donde aplique)
Ver `whiteboard/review_action_plan_20261207.md` (actualizado).
