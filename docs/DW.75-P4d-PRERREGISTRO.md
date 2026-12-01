# DW.75-P4d — PRE-REGISTRO v1: trail conector hacia el pie (visual declarado)

**Estado: PRE-REGISTRO. Sin codigo ejecutado. GO del usuario para abrir el slice.**

Motivo: en la app, los trails de P4b (1 segmento prev->actual, ~0.06 R_E) no
se ven; el usuario pide que hagan ver que las particulas van hacia los polos.

**Honestidad (K3/K5, deuda DW.74):** NO se afirma precipitacion, loss-cone ni
trayectoria fisica. La simulacion NO mueve particulas hacia el polo (DW.74 midio
`realInWindow=0`). El trail sera un **conector parametrico declarado** desde la
posicion real de la particula capturada (marco world, `rot_*p`) hasta su pie
campo-alineado P2 (`footTierra`, world). Es una guia visual de la relacion
declarada particula->pie, NO una trayectoria medida. Etiqueta:
`conector modelo (modelo, no dato medido)`.

## 1. Alcance

- En `SolarWindRiver::updateVisualBuffers()`, sustituir el trail corto
  (prev->actual) por un conector: extremo A = posicion world actual de la
  particula (`verts_`), extremo B = `footTierra` world (P2, sin `rot_`).
- Solo para particulas con plan activo y marcador P3 activo (captura + pie P2
  measurable); sin pie no conector. `kBudget=400`.
- Mismo +1 draw `GL_LINES` que P4b (se reemplaza, no se anade): OFF=2, ON=4.
  Color por estado se mantiene (entrante cian / pie-modelo magenta).
- Marcador P3 GL_POINTS sin cambios. 0 shaders nuevos. Sin tocar OVATION.

## 2. Invariantes y puerta

- OFF byte-id: sin flag, sin conector, 2 draws (hash OFF debe seguir
  `c5c7791a9e65b42bfd6304cffef8fb15a76740e9e9b4b6af19f50ebef7489eab` en Intel).
- ON: 4 draws medidos (declarado==medido), 2 lecturas identicas, 3 frames
  retenidos, 3 bloques/brazo, max(dt_pared)<=100 ms, todos los bloques.
- ON != OFF (overlay real). OVATION byte-id (OFF==ON==ref).
- Fixture P4b/P1: 120 pasos, dt=1/60, speed 400, bz=-5, Dp=2, engine2025,
  sun=(1,0,0), camera (0,0,40), grid 32x16. capturedCount=8, markerCount=8.
- Hash ON nuevo (cambia respecto de P4b); hash OFF y OVATION deben coincidir.
- Sin PASS global/visual/fisico; byte-exacto != correccion visual/fisica.

## 3. Fuera de alcance

- No cambia P1/P2/P3/P5 ni OVATION. No cambia la captura (DW.74 cerrado).
- No afirma que las particulas se mueven al polo; es un conector declarado.
- No reabre DW.74 ni V6. Sin cross-machine.
