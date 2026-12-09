# DW.87 PR2 — PRE-REGISTRO (overlay GL líneas campo v2, flag OFF)

**Estado**: PRE-REGISTRO. Sin merge sin V/A+GO. Sin PASS físico/visual/global.

## Objetivo

Añadir overlay visual de líneas de campo v2 (DW.87-DF PR1, `FieldLineModel`) en MagnetosphereLayer, con flag OFF por defecto, wiring a Bz/Dp/sol vivos. Objetivo visual: que las líneas reflejen compresión/distorsión del estado (r0/Bz/Dp) de forma coherente con Shue/río, con etiqueta honesta.

## Modelo y semántica

- Usa `flmodel::totalFieldSm` + `traceFieldLine` (PR1, ya en master).
- `B_eff_z = C * |g10| / r0(Bz,Dp)^3`, con `C` declarado (default PR1: 1.0). **B_eff no es IMF**.
- **Signo por defecto PR2**: norte (+z_SM), compresión Chapman-Ferraro declarada. Justificación: dry-run PR1 mostró compresión consistente; sur produjo separatriz pero no openTail validado en barrido simple. PR2 **no afirma líneas abiertas/cúspide**.
- Semillas: conjunto fijo declarado (L/lat/meridianos) en SM, trazado determinista; reconstrucción solo al cambiar clave (r0/alpha/tail/B_eff/signo/flag).
- Transformación SM->Tierra/world usando marco existente (`smFrameTierra`/A-F5) con sunDir vivo. Consistencia de marco obligatoria.

## Flag / comportamiento

- `fieldLineV2Mode` (nombre tentativo) OFF por defecto en sim/app/layer/command.
- OFF: byte-id / draws idénticos al baseline (sin nuevas líneas v2).
- ON: dibuja líneas v2 como overlay GL_LINES; no altera magnetopausa/dipolo existentes salvo adición controlada. Extra draws contados y reportados.
- Independiente de `cuspFieldLineMode` (DW.86) y `cuspVisualMode` (DW.71).

## Criterios V/A

1. **OFF byte-id**: con flag OFF, 0 draws extra y salida igual a baseline en tests aplicables.
2. **ON determinista**: misma entrada Bz/Dp/sol/axis => misma geometría/draw count.
3. **Sin NaN/Inf** en vértices generados; guard GL (VAO/VBO!=0).
4. **Coherencia estado**: B_eff aumenta cuando r0 disminuye (compresión); cambio Bz/Dp cambia clave de rebuild.
5. **Conteo draws**: declarado == medido en smoke FBO.
6. **Smoke FBO**: 640x360, doble lectura SHA256, 3 bloques retenidos; OFF!=ON cuando corresponde; no PASS visual/físico/global.
7. **No regressions**: ctest verde, TSAN verde.

## Fuera de alcance

No afirma líneas abiertas reales, cúspide, IMF, Tsyganenko, física medida. No cambia captura/RNG/DW.74. No reabre DW.86. Sin PASS físico/visual/global.

## Riesgos

- Semillas malas pueden dar líneas poco legibles; mitigar con conjunto fijo pequeño.
- Marco SM/Tierra mal aplicado puede desalinear; test rot!=I obligatorio.
- Coste rebuild: solo en cambio de clave.