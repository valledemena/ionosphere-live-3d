# DW.87 PR4 — PRE-REGISTRO (cobertura meridiana v2, flag OFF)

**Estado**: PRE-REGISTRO. Sin merge sin V/A+GO. Sin PASS físico/visual/global.

## Objetivo

Mejorar coherencia 3D del overlay `fieldLineV2` añadiendo meridianos dawn/dusk SM a las semillas declaradas, manteniendo modelo/flags/gates. Sin cambio de física, captura ni RNG.

## Cambio

- Semillas: 4 meridianos SM (+X noon, -X midnight, +Y dawn, -Y dusk), mismas lats `{60,70,75,80,-60,-70,-75,-80}°` y r `{3,5,7,9,11,13,15} R_E`.
- Sin cambio de B_eff (sur C=-1, declarado), clasificación, transform SM->Tierra->engine, ni flag default.

## V/A

1. OFF: v2Count==0, determinista (smoke existente).
2. ON: determinista, v2Count>0, ON!=OFF, >=1 closed, >=1 separatrix-like (smoke existente).
3. ctest/TSAN verde. Sin NaN/Inf.
4. Conteo cambia respecto PR3 por más meridianos (esperado, medido en smoke).

## Honestidad

Modelo analítico 1er orden, no dato medido, B_eff no IMF. Clasificación trazador, no topología medida. No apertura polar/cúspide real. No PASS físico/visual/global.