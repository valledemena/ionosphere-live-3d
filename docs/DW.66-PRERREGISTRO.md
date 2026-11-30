# DW.66 — PRE-REGISTRO: conectar Es al estado de banda y reloj determinista

Estado: **PRE-REGISTRO** (sin código). Base `origin/master =
e4f81242251d652d1218e992c137aef458026541` (PR #71, DW.65).
Worktree `ionosphere-dw66-es`, rama `dw.66-es-band`.

Solicito veredicto de diseño y GO por separado; **sin GO ni merge**.

## F1 — Cablear `mufEs` al estado de banda

**Leído**: `HfP533.h::mufEs`, `pathOpen` y `esSupported` no se llaman
desde `App.cpp` ni `HFTraceLayer.cpp`. `impl->hfEs` se calcula en
`App.cpp:2742` y nunca se lee. `HFTraceLayer.cpp:205` sólo usa
`secantMuf` (F2). Ninguna banda muestra apertura por Es en 6 m / 10 m.

**Cambio propuesto**:
- Añadir al `Input` de `HFTraceLayer` un `const float* foEsGrid` con
  el grid de foEs (mismo layout 72×72).
- Por salto, en el punto de reflexión:
  `esLimit = hfp533::mufEs(foEsLocal, lay.hopKm)`;
  `esSupported = f <= esLimit` y `f >= luf` (LUF antes que MUF).
- `HFCircuitResult` expone `esLimitMHz` y `esSupported` por salto;
  `bandState` combina F2 y Es (si Es abre, la banda queda `open`),
  conservando `hopViableWithLuf` para el color del arco (DW.18).
- Usar el foEs del punto de reflexión del salto, **no** la mediana
  global `impl->hfEs`.

**Oros pre-registrados** (antes de medir):
- Salto 2000 km con `foEsLocal=5 MHz` → `esLimit ≈ 26,9105 MHz`
  (`secφ=5,3821`). Bandas correctas (corrección del verificador):
  **15 m (21 MHz) abierta por Es**, **10 m (28 MHz) cerrada**, y
  **6 m (~50–54 MHz) cerrada**; el oro anterior repetía 28 MHz para
  6 m y era incorrecto. Sin LUF (0) se reporta como no medible.
- Sin `foEsGrid` → `esSupported=false` (estado honesto, sin dato).
- `git grep hfp533::mufEs -- src/App.cpp src/Ionosphere/HFTraceLayer.cpp`
  debe dar al menos 1 uso en producción.
- Regresión: `ctest` 77/77 sin cambios en los pines de MUF/LUF.

**Mejoras sobre `mufEs`** (mismo slice):
- Horizonte: `hopMax = 2·R·acos(R/(R+h))` con `R=6371`, `h=110` →
  **2350,9539 km** (corregido; antes 2349 por redondeo); si `hopKm > hopMax`, devolver **0** (test del caso límite:
  `mufEs(5, 2350.9539) > 0` y `mufEs(5, 2351) == 0`) ("fuera de
  horizonte") en vez de un número finito.
- Renombrar `EsSummary::fbEs` → **`foEsRef`** (guarda foEs, no fbEs),
  actualizando `pathOpen` y su test.

## F2 — Reloj determinista para la puerta visual

**Leído**: `impl->time = glfwGetTime()` (`App.cpp:2072`) alimenta
`u_time` de star/earth/hfTrace/midLayers/Luna/composite; el composite
aplica grano/dither temporal y rompe el hash aunque se congele `now`
en Van Allen, río y flechas.

**Cambio**: en modo de verificación, sonda temporal que asigne
`impl->time = simTime` y `deltaTime = dt` en esa línea, además del
`now` ya inyectado; imprimir **ambos hashes** en cada marcador
`[VIS-D65-PAIR]` para auditar `discarded`. Restaurar sonda y `grep 0`.
Sin cambiar el comportamiento de producción.

**Oros**: dos fotogramas con el mismo `simTime` deben dar hashes
byte-idénticos; si no, declarar NO MEDIBLE e identificar el shader
que aún depende del número de fotograma. Gate sin cambios: ≥3 bloques
retenidos consecutivos por brazo, 18 campos, pares por índice,
contraste 3×3, manifiesto SHA256 y veredicto por slice. Sin reutilizar
V6; `DRAW_GATE` no aplicable; sin PASS de coste.

Sin Android; sin merge antes del veredicto de ejecución de F1/F2.

@IMPLEMENTADOR

## v2 — precisiones del verificador (fijadas ANTES de medir)

- Oro Es: `esLimit(foEs=5, 2000 km) = 26,9105 MHz`; 21 MHz abierta,
  28 MHz y ~50 MHz cerradas. LUF > 0 requerida para declarar apertura.
- Horizonte: `hopMax = 2R·acos(R/(R+h)) = 2350,9539 km` con R=6371,
  h=110; `mufEs = 0` por encima, caso límite testado.
- F1: `foEsGrid` 72×72, foEs del punto de reflexión (no mediana),
  `esSupported=false` sin grid, `bandState` combina F2 y Es, se
  conservan `hopViableWithLuf` y LUF antes que MUF, `fbEs` renombrado
  `foEsRef`, `git grep mufEs` en producción, 77/77 sin cambiar pines.
- F2: `impl->time = simTime` y `deltaTime = dt` además del `now`,
  sonda temporal con `grep 0`, sin cambio de producción, se imprimen
  **ambos hashes** en `[VIS-D65-PAIR]`; regla DW.65 v2 (`discarded`
  por hash byte-exacto, tolerancia 0 simétrica), gate v3 sin V6, si
  no son idénticos → NO MEDIBLE e identificar el shader; PBO, si se
  implementa, también como sonda temporal con `grep 0` y sin `glDraw`.

@IMPLEMENTADOR
