# DW.74-DC-P1 PR2 — PRE-REGISTRO (kernel w(d) captura geométrica boca, flag OFF)

**Estado**: PRE-REGISTRO BORRADOR. Requiere V/A+GO antes de implementar. Sin PASS físico/visual/global.

## Objetivo

Implementar captura geométrica condicionada a proximidad a boca cúspide declarada (kernel w(d)), detrás de flag OFF por defecto, con bandas N_cap medidas por fixture (no físicas). Reemplaza la condición actual `inWindow && rng < kFcap` solo cuando el nuevo flag está ON.

## Datos de entrada (PR1, obs)

Fixture de referencia (Bz=-5, Dp=2nPa, speed=400, sun=+X, 600 pasos, UCRT64): `captured=9 tested=376 inWinReal=0`, `minD=2.454RE`, `near<1.5=0 near<2.0=0 near<3.0=6 near<5.0RE=38`. Conteos exactos platform-sensibles; gate por determinismo/invariantes.

Implicación: un kernel con radio <=2 RE produce ~0 candidatos en esta fixture. El radio/banda debe derivarse del histograma medido, no de intuición física.

## Diseño propuesto (a validar en V/A)

- **Flag**: `cuspMouthCaptureMode` (nombre tentativo) OFF por defecto. OFF = byte-id/comportamiento idéntico al actual.
- **Boca declarada**: proxy geométrico PR1: `footDir(±Lambda_c, MLT12, frame,sun)*r0_shue(bz,dp)`. Declarado, no medido.
- **Kernel w(d)**: declarada. Candidato inicial: `w(d)=clamp(1-d/R,0,1)`, R declarado (tentativo R=4 RE, da ~? candidatos en fixture; debe medirse antes de fijar). Alternativa: escalón suave. **No es física**.
- **Decisión de captura**: cuando ON, en el punto de test (mismo gate temporal que hoy: `!tested && push>1.0f`), si `min(dN,dS) <= R`, entonces `captured = rng_.next() < w(d)*FcapMouth` (FcapMouth declarado). Si no pasa kernel, no captura por este camino. La ventana MLT/MLAT actual puede usarse como gate adicional o reemplazarse — **decisión V/A requerida**.
- **RNG**: cambia la secuencia cuando ON (nuevo consumo RNG condicionado a geometría). Debe declararse explícitamente; OFF sin cambio RNG. Determinismo bit a bit con misma semilla.

## Criterios V/A (propuestos)

1. **OFF byte-id**: con flag OFF, captured/tested/inWin/footprints idénticos al baseline en fixture (determinismo cross-platform por invariantes o hash donde estable).
2. **ON determinista**: misma semilla/entrada => mismo resultado.
3. **Bandas N_cap medidas por fixture**: ejecutar fixture antes de fijar umbrales; documentar N_cap observado y fijar banda [min,max] de construcción. No banda física.
4. **Sin NaN/Inf**.
5. **RNG documentado**: el prereg/commit declara que ON consume RNG en puntos distintos.
6. **No regresión DW.74 existentes**: tests P1/P1b/P1d/DA siguen verdes (OFF path).
7. **ctest/TSAN verde**.

## Fuera de alcance / honestidad

No afirma captura física, ni reconexión, ni boca real medida. Proxy geométrico declarado. No PASS físico/visual/global. DW.74 sigue pausado como físico. No implementa P0b disco 16RE ni pEntrySm en este PR2 salvo que V/A lo incluya explícitamente.

## Riesgos

- **RNG/captura cambia con ON**: puede afectar conteos downstream; todos los tests existentes deben correr con OFF.
- **Radio R sensible**: obs muestra near<2RE=0; elegir R mal da 0 capturas o demasiadas. Mitigar con fixture medido antes de fijar.
- **Mouth proxy grueso**: puede seleccionar partículas no físicamente relevantes. Etiquetar siempre como modelo declarado.

## Preguntas para V/A

1. ¿R inicial 4 RE (lineal) o 5 RE, o medir ambos en fixture antes de decidir?
2. ¿Mantener gate MLT/MLAT actual como AND adicional, o reemplazarlo por solo kernel geométrico?
3. ¿Incluir pEntrySm en PR2 o diferir a PR3?