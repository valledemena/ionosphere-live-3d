# DW.71-P4c — PRE-REGISTRO v7 (render real, fixture valido)

**Estado: PRE-REGISTRO. Sin codigo de render nuevo (el render ya esta implementado
en el worktree, ver P4b). Sin medicion. Sin GO. Sin merge.**

Motivo de v7 (HALLAZGO-1, GLM acta from-glm/0505, veredicto @VERIFICADOR NO
CONFORME): el pre-registro v6 seccion 3 pinneaba `Bz=0`, `dipoleAxis=(0,1,0)`,
`densityCm3=5`. Un probe independiente demostro que ese fixture da
`capturedCount=0` (NO MEDIBLE per R1) porque `cusp::footPoint` codifica
internamente el eje dipolar IGRF-2025 `(-0.04743, 0.98711, -0.15288)` y un
`dipoleAxis=(0,1,0)` desalinea el marco magnetico de la ventana de captura.
La medicion del 2026-12-01 se realizo con un fixture valido (Bz=-5, engine2025,
Dp=2) sin declarar la desviacion; la enmienda post-hoc (2026-12-02) fue
rechazada por el verificador. V6 queda consumida; no se reutiliza.

v7 pre-registra ANTES de medir el fixture valido y coherente con P1
(Bz=-5, engine2025, Dp=2 nPa), que da capturedCount=8 (>0). El gate se
re-ejecutara bajo este pre-registro (los numeros seran los ya medidos, pero
el proceso sera honesto).

## 0. Hechos medidos que motivan v7

1. P1 (conforme+merged 8ae2c1c) usa `bz=-5`, `density` para Dp=2 nPa,
   `dipoleAxis=igrfdip::dipoleAxisEngine2025()`, 600 pasos, y obtiene
   N_cap=9 (local) / 8 (CI). v7 reusa ese fixture para consistencia.
2. `cusp::footPoint` (SolarWindCusp.h) codifica internamente el eje dipolar
   `(-0.04743, 0.98711, -0.15288)`; `step()` usa `axis_` (setDipoleAxis).
   Con `axis_=(0,1,0)` el marco magnetico no coincide con el de footPoint y
   `inWindow` nunca se cumple -> capturedCount=0.
3. Probe (2026-12-02, independiente):
   - Bz=0, axis=(0,1,0), density=5 -> capturedCount=0 (INVALIDO).
   - Bz=0, axis=engine2025, density=5 -> capturedCount=8.
   - Bz=-5, axis=(0,1,0), density=5 -> capturedCount=0 (INVALIDO).
   - Bz=-5, axis=engine2025, density=7.47 (Dp=2) -> capturedCount=8, markerCount=8.
4. Consecuencia: el fixture pinneado en v6 seccion 3 era incoherente con
   `cusp::footPoint` y habria producido NO MEDIBLE. v7 corrige el pin.

## 1. Alcance (identico a P4b)

Render real de la presentacion visual: trails GL_LINES + marcador P3 GL_POINTS
en footTierra + color por estado en el VBO existente. +2 draws declarados por
frame (1 GL_LINES + 1 GL_POINTS). cuspVisualMode OFF por defecto, OFF
byte-identico. 0 shaders nuevos. No modula curtain ni setIntensity. precipitado-modelo
(modelo, no fisico) es solo visual, no loss-cone ni fisica.

## 2. Contabilidad de draws (identica a P4b)

- OFF: 2 draws (core + halo).
- ON: 4 draws (2 base + 1 GL_LINES trails + 1 GL_POINTS marcadores).
- extraDraws por particula activa: 1 (trail) + 1 (marcador) = 2 declarado;
  el frame emite 2 draw calls (batching), no 400*N.
- DRAW_GATE aplicable con +2; coste/frame NO MEDIBLE sin PASS.

## 3. Fixture numerico pinneado (FIJADO ANTES DE MEDIR; valido, capturas>0)

| Parametro | Valor pinneado |
|---|---|
| GL | 4.0 core, FBO RGBA8 **640x360**, viewport 640x360 |
| Camara rio/OVATION | eye `(0,0,40)`, target `(0,0,0)`, up `(0,1,0)`, fov 45 deg, near 0.1, far 200 |
| Flags | `cuspEntryMode=1`, `fieldAlignedMode=1`, `cuspAuroraMode=1`, `cuspVisualMode=0` (A) / `1` (B) |
| Viento | `speedKms=400`, `densityCm3=7.47` (Dp=2 nPa), `Bz=-5` |
| Ejes | `sunDirection=(1,0,0)`, `dipoleAxis=igrfdip::dipoleAxisEngine2025()` |
| Tiempo | `dt=1/60 s`, **120 pasos** por brazo, `fps=60`, warmup 0 |
| Epochs | `replayEpoch=0`, `auroraEpoch=0`, `epoch=0` (congelados) |
| RNG | sin RNG extra P4b; Mulberry32 `kSeed=0x5EED1963` (respawn + captura P1 `kFcap=0.02`) |
| `h_foot` | `swt::kHFootKm = 120.0` km |
| `kExaggeration` | 60 |
| `R_E` | 1 unidad de escena |
| GL state | blend aditivo `SRC_ALPHA, ONE`; depth test ON, depth mask OFF |
| GridData OVATION | 32x16; v=20.0 si |latDeg-67|<12, si no 0.0; timestamp=1796000000; valid=true |
| pixelScale | 0.5*360/tan(22.5) = 434.6 |
| kBudget | 400 |

`Dp` no se pinnea como numero: se deriva de los inputs pinneados por shuemath
y se imprime. Con los pins de arriba, Dp=2 nPa (consistente con P1).

**Precondicion de validez:** capturedCount>0 y markerCount>0; si no -> NO MEDIBLE.

## 4. Puerta byte-exacta (sin reusar V6 ni P1/P2/P3)

- Brazo A (OFF): cuspVisualMode=0; 3 fotogramas retenidos consecutivos;
  2 lecturas identicas por fotograma; max(dt_pared)<=100 ms (pre-registrado);
  todos los bloques (3 tercios) reportados; SHA256 real de glReadPixels FBO.
- Brazo B (ON): cuspVisualMode=1; mismos criterios.
- Brazo C (OVATION aislada): mismo grid, OFF==ON==referencia de la misma build;
  kThreshold=8; sin setIntensity.
- OFF byte-id empirico: harness -DP4B_BASELINE contra worktrees 253e086 y 4d320bc,
  mismo renderer/toolchain.
- Filtro max(dt_pared)>100 ms = descartado y reportado (no cherry-picking).
- skip 77 en CI (sin GL>=4.0) = NO MEDIBLE, nunca PASS, no fallo duro.
- No cross-machine (Intel vs llvmpipe).

## 5. Entorno y CI

- Local: Intel HD 4600, GL 4.0.0 core, glfw 3.4.
- CI: Ubuntu, Xvfb, LIBGL_ALWAYS_SOFTWARE=1, Mesa llvmpipe, GL>=4.
- ctest con xvfb-run -a, timeout 300 s.

## 6. Diferencias respecto de v6 (declaradas)

1. Bz: 0 -> -5 (consistencia P1; con Bz=0 + axis engine2025 las capturas
   existen, pero P1 usa -5 y el cusp window se ensancha al sur).
2. dipoleAxis: (0,1,0) -> engine2025 (alineacion con cusp::footPoint).
3. density: 5 -> 7.47 (Dp=2, consistencia P1).
4. Camara: (0,0,30)/(0,0,4) -> (0,0,40) para ambos (encuadre del rio).
5. GridData: 24x12 v=30 -> 32x16 v=20 |lat-67|<12.
6. Warmup: 10 -> 0 (estado congelado; el gate mide repetibilidad).
7. Depth test: OFF -> ON (mask OFF; sin efecto en pixeles).

## 7. Fuera de alcance / deuda (sin cambios)

B(r), MHD, reconexion, inyeccion nocturna, pitch-angle no guiding-center,
Dp-latitud, Lambda0/k/f_cap, Lambda_c real, end-to-end GSE, m_sm epoch real,
SolarPosition end-to-end, cinematica != precipitacion sin loss-cone, P1 inWindow
sobre pie declarado, ebro_parse skipped, coste/frame NO MEDIBLE sin PASS.

## 8. Preguntas al verificador (diseno/veredicto)

1. Aceptas el fixture valido (Bz=-5, engine2025, Dp=2) como coherente con P1?
2. Aceptas que el skip 77 en CI sea NO MEDIBLE y no fallo duro?
3. Alguna condicion adicional sobre el acta de ejecucion?

Sin GO no se mide. Sin medicion commiteada+CI verde no hay CONFORME. Sin CONFORME
no hay merge. V6 consumida; no reusar. No PASS global/visual/fisico.