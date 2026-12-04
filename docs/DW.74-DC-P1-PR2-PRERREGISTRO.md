# DW.74-DC-P1 PR2 — PRERREGISTRO (kernel w(d) captura geométrica boca, flag OFF)

**Estado**: PRERREGISTRO con V/A+GO usuario. Sin PASS físico/visual/global.

## Objetivo

Implementar captura geométrica condicionada a proximidad a boca cúspide declarada (kernel w(d)), detrás de flag OFF por defecto, con bandas N_cap medidas por fixture (no físicas). OFF = byte-id/baseline.

## Datos PR1 (obs)

Fixture ref (Bz=-5, Dp=2nPa, speed=400, sun=+X, 600 pasos): `minD=2.454RE`, `near<1.5=0 near<2.0=0 near<3.0=6 near<5.0=38`. Conteos platform-sensibles; gate determinismo/invariantes.

## Decisiones V/A (GO)

1. **R medido antes de fijar**: R=3/4/5/6 medidos. Elegido **R=5.0 RE** (lineal), **FcapMouth=1.0** (declarado, no físico). R=5 da 38 candidatos en fixture ref; E[Ncap]~8.05 (modelo lineal), ON medido local=11.
2. **Gate**: cuando ON, reemplaza `inWindow && rng<kFcap` por kernel geométrico `d<=R && rng<w(d)*FcapMouth`. Mismo punto de test (`!tested && push>1`). No AND con ventana MLT/MLAT.
3. **pEntrySm**: diferido a PR3.

## Diseño implementado

- Flag `cuspMouthCaptureMode` OFF por defecto. OFF: comportamiento idéntico (RNG/captura legacy).
- Boca declarada proxy: `footDir(±Lambda_c, MLT12, frame,sun)*r0_shue(bz,dp)`.
- Kernel: `w(d)=clamp(1-d/R,0,1)`, R=5 RE, FcapMouth=1.0. Declarado, no físico.
- ON consume RNG distinto (declarado); determinismo bit a bit con misma semilla.

## Criterios V/A

1. **OFF == default**: captured/tested iguales (determinismo, sin cambio).
2. **ON determinista**.
3. **Banda N_cap construcción**: ON captured en [1,30] para fixture ref (medido local 11). No banda física.
4. **Invariantes**: inWin<=tested, captured>=0.
5. **ctest/TSAN verde**. No regresión tests DW.74 existentes.

## Honestidad

Boca proxy geométrica declarada, no medida. Kernel/fracción declarados, no físicos. DW.74 sigue pausado como físico. No PASS físico/visual/global.