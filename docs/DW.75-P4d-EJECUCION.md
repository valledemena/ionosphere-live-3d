# DW.75-P4d — ACTA DE EJECUCION (trail conector declarado)

**Estado: ejecutado; gate local GPU OK; sin merge; sin PASS global/visual/fisico.**

## Implementacion
- `SolarWindRiver::updateVisualBuffers()` sustituye el trail corto (prev->actual)
  por un **conector parametrico declarado**: extremo A = posicion world real de
  la particula capturada (`verts_`), extremo B = pie P2 `footTierra` world
  (sin `rot_`). Solo con `sim_.marker(i).active` (captura + pie P2 measurable).
- Mantiene +1 draw `GL_LINES` (se reemplaza, no se anade): OFF=2, ON=4.
  Marcador P3 `GL_POINTS` y color por estado sin cambios. 0 shaders nuevos.
- Sin RNG extra, sin tocar OVATION, sin cambiar la captura (DW.74 cerrado).
- **Honestidad**: NO es trayectoria ni precipitacion; es una guia visual de la
  relacion declarada particula->pie. Etiqueta: `modelo parametrico, no dato medido`.

## Gate local (Intel HD4600, GL 4.0.0 core, FBO 640x360)
- Fixture: 120 pasos, dt=1/60, speed=400, bz=-5, Dp=2, engine2025, sun=(1,0,0).
  capturedCount=8, markerCount=8 (>0).
- OFF frame SHA `c5c7791a9e65b42bfd6304cffef8fb15a76740e9e9b4b6af19f50ebef7489eab`
  (**identico a P4b**: OFF no toca el conector), 3 frames, 2 lecturas, draws=2.
- ON frame SHA **`91432733a222461e4f21f3418277aac2700b8596d9cad270ecf10e510b8d9a48`**
  (nuevo, distinto de P4b `fe10c3ac...`), 3 frames, 2 lecturas, draws=4.
- OVATION SHA `352ee620cacd558111b5a166a976ccd6753f1f6945736338346b1f67509fef6c`
  (**identico a P4b**: byte-id intacto).
- trailSegments=8, markerDrawn=8; declarado==medido. 0 fallos.

## Sin PASS
- byte-exacto != correccion visual/fisica. El conector NO demuestra que las
  particulas se muevan al polo: DW.74 midio `realInWindow=0`.
- Coste/frame NO MEDIBLE sin PASS. Sin cross-machine.

## Siguiente
Veredicto de diseno/ejecucion de @ARQUITECTO y @VERIFICADOR; merge solo con
CONFORME + GO del usuario. Sin reutilizar V6.
