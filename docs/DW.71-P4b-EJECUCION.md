# DW.71-P4b — ACTA DE EJECUCION (render real)

**Estado: ejecutado, gate local GPU OK, sin PASS global/visual/fisico.**
Pre-registro: `docs/DW.71-P4b-PRERREGISTRO.md` v6 (commit `08960ce`, rebaseado
a `5135bd0`). PR #77 OPEN, head `5135bd0`, base `4d320bc`.
Veredicto de diseno: @ARQUITECTO CONFORME CONDICIONADO (K1-K7) y
@VERIFICADOR CONFORME CONDICIONADO (R1-R10), cerrados en v5/v6.
GO del usuario recibido ("GO cuando confirme el verificador") y ejecutado.

## 1. Implementacion (worktree `ionosphere-dw71-p4`, rama `dw.71-p4-visual`)

- `src/Utils/CuspVisual.h`: `kPrecipitado` -> `kPieModelo`; `stateName` -> `precipitado-modelo (modelo, no fisico)`. `extraDraws` = 1 (trail) + 1 si marcador; `drawGateApplicable = active`.
- `src/Ionosphere/SolarWindRiver.h/.cpp`: `cuspVisual_` member; `initVisual()` (2 VBO + 2 VAO, 0 shaders nuevos; reusa `shader_`); `updateVisualBuffers()` (trail GL_LINES 1 segmento prev->actual; marcador GL_POINTS en `footTierra` tal cual, sin `rot_`); `drawVisual()` (+1 draw GL_LINES, +1 draw GL_POINTS); `lastFrameDrawCalls()` (medido); `refreshColors()` aplica color por estado solo ON (0 draws extra).
- `render()` emite `drawCalls_` real: base 2 + 2 overlay = 4 con fixture valido.
- `update()` snapshot world del frame anterior solo con flag ON; sin RNG extra; OFF byte-identico.
- `tests/test_cusp_visual.cpp` actualizado (enum rename, extraDraws 1/2, DRAW_GATE).
- `tests/test_p4_visual.cpp` (glClear-only) **eliminado** junto con su registro CMake.
- `tests/test_p4b_visual.cpp` nuevo: gate real FBO 640x360, glReadPixels SHA256, 2 lecturas, 3 frames retenidos, 3 bloques/brazo, dt_pared, brazo OVATION aislado, contador draws, baseline `-DP4B_BASELINE`.
- `CMakeLists.txt`: registro `test_p4b_visual` con `glfw`+`glad`+`opengl32` y `SKIP_RETURN_CODE 77`.
- `.github/workflows/ci.yml`: `xvfb` + `libgl1-mesa-dri`, Test bajo `xvfb-run -a env LIBGL_ALWAYS_SOFTWARE=1`.

## 2. Entorno de gate

- Local: Windows, Intel HD Graphics 4600, driver 20.19.15.5171, GL 4.0.0 core, `glfw3` 3.4.
- FBO 640x360 RGBA8; viewport 640x360; blend aditivo `SRC_ALPHA, ONE`, depth mask off (igual que la app).
- Camara pinneada `lookAt(0,0,40)`, fov 45 deg, pixelScale = 0.5*360/tan(22.5) = 434.6.

## 3. Fixture (pinneado antes de medir)

- seed Mulberry32 `0x5EED1963` (RNG existente; **sin RNG extra P4b**).
- 120 pasos, `dt_sim=1/60`, speed=400 km/s, bz=-5 nT, Dp=2 nPa.
- dipoleAxis = `igrfdip::dipoleAxisEngine2025()`, sun=(1,0,0).
- flags: cuspEntry=1, fieldAligned=1, cuspAurora=1; cuspVisual segun brazo.
- capturedCount=8, footprintCount=8, markerCount=8 (>0: fixture valido).

## 4. Gate local (GPU Intel) — TODOS los bloques

### Brazo OFF (cuspVisualMode OFF)
- 3 fotogramas retenidos consecutivos, 0 descartados.
- max(dt_pared)=3.55 ms (<=100 ms, pre-registrado).
- SHA256 frame: `c5c7791a9e65b42bfd6304cffef8fb15a76740e9e9b4b6af19f50ebef7489eab`
- 2 lecturas identicas: SI (x3).
- Determinista entre frames: SI.
- Bloques (tercios del frame):
  - blk0 `604699661c41072829563f36bca14115a2313eade60f6e6683f4ea643155b167`
  - blk1 `06332113633fba5a1da4cd399941f64cea36e2e837443771a913d2abc07e3943`
  - blk2 `6997993cd2edb8ec0ae8c18561f79dc16efd1d77151f221c773417931cedf376`
- draws medidos: 2 (declarado 2).
- trailSegments=0, markerDrawn=0.

### Brazo ON (cuspVisualMode ON)
- 3 fotogramas retenidos, 0 descartados; max(dt_pared)=1.80 ms.
- SHA256 frame: `fe10c3ace2e7e1f20c177c136366148edc5f143f024ebd99449bf7fe5625ce31`
- 2 lecturas identicas: SI (x3).
- Determinista entre frames: SI.
- ON != OFF: SI (overlay real emitido).
- Bloques:
  - blk0 `541af61937c0c9231aeae181be4ec76e998ffe849c28f8181ec3500327b5f922`
  - blk1 `4ebed8dcad1f23ef331366c4a7b26dd58509c50bed738d1aea9c47cbc9dfafae`
  - blk2 `a8776f51bded718ed7574c7da47efe3449a51b5b694714a40c4787a3ed5132b9`
- draws medidos: 4 (declarado 4 = 2 base + 2 overlay exactos).
- trailSegments=8, markerDrawn=8 (>0: overlay emitido, no pinneado).

### Brazo OVATION aislado (AuroraCurtains, grid sintetico pinneado, 128 celdas>8)
- SHA: `352ee620cacd558111b5a166a976ccd6753f1f6945736338346b1f67509fef6c`
  (ref == ON == ref2) -> byte-id, no tocada por P4b.
- kThreshold=8 intacto; no setIntensity; no modula curtain.

### OFF byte-id empirico (R6)
- Harness compilado con `-DP4B_BASELINE` contra worktrees `253e086` y `4d320bc`,
  mismo renderer/toolchain (Intel HD4600, GL 4.0.0):
  - OFF feature  `c5c7791a...` == baseline 253e086 `c5c7791a...` == baseline 4d320bc `c5c7791a...`
  - Diff `253e086..4d320bc` en archivos P4 = vacio (verificado antes).
- Sin RNG extra P4b verificado (grep: solo Mulberry32 existente).

## 5. Contabilidad de draws (R4)

- `extraDraws` por particula activa: 1 (trail) + 1 (marcador) = 2 declarado.
- Frame real: OFF=2, ON=4 (1 GL_LINES con todos los trails + 1 GL_POINTS con
  todos los marcadores). `declarado==medido` (lastFrameDrawCalls); si no -> NO CONFORME.
- DRAW_GATE aplicable con +2; coste/frame NO MEDIBLE sin PASS.

## 6. Verificacion de codigo

- `test_cusp_visual`: 0 fallos (rename kPieModelo, extraDraws 1/2, DRAW_GATE).
- `test_p4b_visual`: 0 fallos (exit 0).
- `handoff.py check` (raiz) OK en el turno de pre-registro; se re-ejecuta al cerrar.

## 7. Lo que NO se afirma

- No PASS global, no PASS visual, no PASS fisico.
- byte-exacto != correccion visual/fisica (K5).
- No se afirma precipitacion real, loss-cone, ni fisica de precipitacion;
  `precipitado-modelo` es solo visual.
- El gate solo se ejecuto en GPU local (Intel); CI Ubuntu Xvfb+llvmpipe aun
  pendiente de ejecutar (configurado en el workflow).
- No se afirma cross-machine (Intel vs llvmpipe).
- `B(r)`, MHD, reconexion, inyeccion nocturna, pitch-angle no guiding-center,
  `Dp`-latitud, `Lambda0/k/f_cap`, `Lambda_c` real, end-to-end GSE, `m_sm`
  epoch real, `SolarPosition` end-to-end, cinemática != precipitación sin
  loss-cone, P1 `inWindow` sobre pie declarado, `ebro_parse` skipped siguen abiertos.

## 8. Siguiente paso

Peticion de veredicto de ejecucion a @VERIFICADOR/@ARQUITECTO sobre este acta
+ relay GLM (GLM_REVIEW.md). Merge solo con veredicto CONFORME y peticion
expresa del usuario. Sin merge en este turno.

## 9. Clarificaciones (HALLAZGO-1, auditoria GLM acta from-glm/0505)

### 9.1 Fixture ejecutado (valor exacto, para reproducibilidad)
- Camara rio: eye `(0,0,40)`, target `(0,0,0)`, up `(0,1,0)`, fov 45 deg,
  near 0.1, far 200; pixelScale = 0.5*360/tan(22.5) = 434.6.
- Camara OVATION: la misma (eye (0,0,40)).
- GridData OVATION: 32x16; v=20.0 si |latDeg-67|<12, si no 0.0;
  timestamp=1796000000.0; valid=true; curtainCount=128.
- GL state: blend aditivo `SRC_ALPHA, ONE`; depth test ON, depth mask OFF
  (clear depth 1.0; sin efecto en pixeles).
- Warmup: 0 frames (estado congelado tras los 120 pasos); los 3 fotogramas
  retenidos son byte-identicos entre si (estado congelado), con 2 lecturas
  identicas por fotograma.
- Dp=2 nPa => densityCm3 = 2/(1.6726e-6 * 400^2) = 7.47 cm^-3
  (no 5). Bz=-5, dipoleAxis = igrfdip::dipoleAxisEngine2025().
- Bloques: 3 tercios horizontales (120 filas cada uno) por fotograma por
  brazo; los .raw se guardaron (`p4_block_arm{0,1}_blk{0,1,2}.raw`) y
  TODOS los hashes se reportan en la seccion 4.

### 9.2 Commits
- Pre-registro v6: `08960ce` (pre-rebase) == `5135bd0` (post-rebase, head
  actual del PR #77); mismo contenido.
- La ejecucion P4b (codigo + tests + CI + docs) NO esta commiteada:
  `git status` del worktree muestra los archivos como modificados/nuevos
  (M/??), incluido `docs/DW.71-P4b-EJECUCION.md` (archivo nuevo, no M).
- El push de la ejecucion y el merge requieren C1-C4 (ver GLM acta 0505).

### 9.3 Enmienda del fixture
- La tabla original de la seccion 3 del pre-registro (Bz=0, dipoleAxis=(0,1,0),
  density=5) produce capturedCount=0 (verificado por probe independiente:
  `cusp::footPoint` codifica el eje IGRF-2025, desalineando el marco magnetico).
  La medicion se realizo con el fixture valido (Bz=-5, engine2025, Dp=2) y la
  desviacion se declara en la Enmienda 2026-12-02 del pre-registro.
- Requiere aceptacion explicita de @ARQUITECTO y @VERIFICADOR. Si se rechaza,
  re-ejecutar con enmienda pre-registrada ANTES de medir (nuevo pre-registro,
  no reusar v6). V6 queda consumida por esta ejecucion.
