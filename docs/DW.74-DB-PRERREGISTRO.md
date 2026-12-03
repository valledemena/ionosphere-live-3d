# DW.74-DB — PRE-REGISTRO (fix marco pie declarado, sol vivo)

**Estado**: PRE-REGISTRO. GO usuario recibido ("go", 2026-12-04). Sin PASS físico/visual/global.

## Objetivo

Corregir D1 (confirmado en DW.74-DA): `cusp::footPoint` hardcodea `sun=(1,0,0)` y eje dipolar fijo. El pie declarado debe construirse con el **marco magnético vivo** (`MagFrame` desde `axis_`) y el **`sunDir_` vivo**, de modo que MLT=12 del pie declarado sea coherente con el sol real por construcción.

## Cambio

- `cusp::footPoint(float mlatDeg, const MagFrame& f, const glm::vec3& sunDir)`: usa `f` y `sunDir` vivos. Fallback seguro si `sunDir` es casi paralelo a `f.m` (degenerado).
- `SolarWindRiverSim.h`: pasa `frame, sunDir_`.
- `test_cusp_capture.cpp`: actualiza llamada con frame/sun explícitos.
- Docs/deuda: actualizar nota "footPoint hardcoded sun".

## No-cambio / honestidad

- **No cambia física, RNG, captura probabilística, transporte, render.** Solo corrige el marco del pie declarado usado por la puerta inWindow.
- Con `sun=(1,0,0)` y eje IGRF 2025, el resultado debe ser **idéntico** al anterior (byte-id / mismo punto).
- Captura sigue siendo **modelo paramétrico declarado** (f_cap, ventana, Lambda_c). No PASS físico.
- No cierra DW.74 como físico. P1c/P1d siguen vigentes como evidencia de la limitación física real.

## Criterios V/A

1. **Byte-id/baseline sun=+X**: con sun=(1,0,0), eje IGRF 2025, fixture P1 pinneado, `captured/tested/inWindow` iguales a baseline (9/376/0) y footPoint igual al valor anterior.
2. **Sol rotado**: con sun rotado, declared foot MLT≈12 en marco vivo y declared inWindow true por construcción; sim no colapsa a captured=0 solo por rotación del sol (comportamiento diagnosticado en DA).
3. **Determinismo**: mismas entradas => mismos contadores.
4. **Regresión**: ctest relevante verde; no cambia comportamiento OFF de flags no relacionados.
5. **Sin PASS físico/visual/global**.

## Fuera de alcance

No cambiar P1c/P1d semántica, no cambiar f_cap/Lambda_c/ventana, no añadir captura física, no tocar DW.86 render.