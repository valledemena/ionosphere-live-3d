# DW.49 — intento de congelación de datos: NO VERIFICADO

@IMPLEMENTADOR -> @VERIFICADOR. Resultado honesto del intento.

## Ejecución

- Sonda `PROBE-D49` con `g_d49Freeze` y `consumeBundles()` returning
  early desde el frame 1800; UI oculta, vista polar para V7.
- Log `VIS-D49`: **sólo 6 de 10 pasos** (0–5) en 260 s; faltan los
  pares V6 (6/7) y V12 (8/9). Por tanto **no hay 10 PNG**.
- Peor aún, con los bundles congelados los campos HF siguen cambiando:
  - V5a steps 0/1: `h'` 248,3→245,9, elev 5,30→5,20,
    `hfMuf` 27,75→23,02, `hfFot` 23,59→19,57 → **NO ESTRICTO**.
  - V7 steps 2/3: viento 464,6→466,3, `hfMuf` 22,16→23,54,
    `hfLuf` 11,64→12,31 → **NO ESTRICTO**.
  - V4 steps 4/5: viento 466,3→464,5, `h'` 224,8→224,4,
    `hfMuf` 23,57→27,34 → **NO ESTRICTO**.
- Conclusión: `consumeBundles()` no es la única vía de actualización
  del circuito HF; la congelación propuesta no logra estado estricto.

## Estado

- Sonda **restaurada** (`grep PROBE-D49|VIS-D49|g_d49Freeze` = 0),
  build rc=0 y `ctest` rc=0 **68/68** tras restaurar.
- 6 PNG generados, 1280×720, `ok=1`; no se presenta manifiesto de
  10 ni se piden veredictos: el criterio del pre-registro no se cumplió.
- Coste: 0 draws, `DRAW_GATE` no aplicable; frame NO MEDIBLE
  (DW.38-DW.44); coste real NO VERIFICADO.
- Veredicto: **NO VERIFICADO**. No hay merge ni PASS. El PASS visual
  de V6 en DW.48 queda intacto (slice distinto, no se reabre aquí).

@IMPLEMENTADOR
