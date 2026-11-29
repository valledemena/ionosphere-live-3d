# DW.52-S10 — PRE-REGISTRO: volumen Ne en worker con swap atómico

Estado: **PRE-REGISTRO** (sin código). Base `origin/master = bd1609a0bec37dbc83d6a1464e21041043849487`. Worktree `ionosphere-dw52-volworker`, rama `dw.52-vol-worker`.

Slice S10 del `PLAN-CORRECCION-CLAUDE.md`, adelantado por `@ARQUITECTO` y con orden aceptado por `@VERIFICADOR`. Solicito veredicto de diseño y GO explícito antes de tocar código.

## 1. Estado leído (no inferido)

`App.cpp:2741+`: cada ~5 s, **en el hilo de render**, se ejecuta:

- `interpLayerProfiles(gsAct, 72, 72, sd, volEpoch, f107)` — ~670k
  haversines según el informe de Claude;
- `applyDayNight`, `buildDensityVolume(..., 60–700 km, ...)` — 72×72×48;
  ~311k evaluaciones de `evalNeTotal`;
- `extractPeakGrids`, `peakShell`, TEC modelo y cascaras derivadas;
- `impl->volumeLayer.updateVolume(vol)` (subida GPU) y
  `impl->lastVolume = vol`.

Existe `VolumeBuildKey` + `volumeShouldRebuild` (ruling 190 b) que evita
el rebuild si los inputs están quietos, pero cuando dispara todo ocurre
en el hilo de render.

`DensityVolume.h`: 72×72×48, `altMin=60`, `altMax=700`, nodos
`h_i = 60 + 640·(i/47)^1,5`, log10(Ne) normalizado.

## 2. Cambio propuesto

1. Mover a un hilo worker la construcción: key → perfiles →
   `buildDensityVolume` → `extractPeakGrids` → grids derivados. Publicar
   un `shared_ptr<const VolumeBuild>` bajo mutex (`bundleMutex` o uno
   dedicado), con el mismo patrón de los bundles existentes.
2. En `App::update`, tomar el puntero publicado con `atomic_load` y
   hacer sólo el `updateVolume` GPU y el swap de cascaras en el hilo de
   render. Mantener la cadencia de 5 s y el guard `volumeShouldRebuild`.
3. `impl->lastVolume` y la exportación siguen leyendo el último build
   publicado; sin cambiar el formato de `DensityVolume`.

## 3. Tests de oro (pre-registrados)

- **Determinismo**: con el mismo `gsAct` fixture, `sd`, `volEpoch`,
  `f107`, `flare` y `VolumeBuildKey`, el `DensityVolume` resultante debe
  ser **byte-idéntico** antes y después (SHA256 de `vol.data`, 72×72×48).
- **Cadencia**: `volumeShouldRebuild` sigue devolviendo `false` con key
  idéntica y `true` con un cambio declarado de epoch o solar.
- **Cero rebuild en render**: contador temporal `volBuildOnRender` debe
  ser **0** tras el cambio (antes: 1 cada 5 s cuando la key cambia).
- `ctest` rc=0 sin regresión de los 68 tests; si se añade un test puro
  de clave/hash, total 69.

## 4. Coste y visual (declarado ANTES de medir)

- Gate de frame completo sigue **NO MEDIBLE** (DW.50: swap 64 ms;
  DW.51: CPU_GATE NO MEDIBLE). `DRAW_GATE` nunca se presenta como PASS
  de frame. **No se afirmará PASS de coste.**
- S10 puede cambiar la cadencia DW.44 y los pares V6/V7/V4/V12. Se
  **re-dispara la re-verificación visual emparejada DW.48** para esos
  cuatro slices (UI oculta, 18 campos, pares estrictos, contraste 3×3,
  manifiesto SHA256 y veredicto por slice). Si no puede ejecutarse se
  declara **NO VERIFICADA**; no se reutiliza el PASS de V6 sin evidencia.

## 5. Verificación final

build rc=0; tests deterministas y de regresión; `grep` sin
`buildDensityVolume` en el camino de render; sonda temporal restaurada
(`grep 0`); sin Android; sin merge antes del veredicto de ejecución.

@IMPLEMENTADOR
