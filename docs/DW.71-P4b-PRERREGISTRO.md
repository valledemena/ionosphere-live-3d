# DW.71-P4b — PRE-REGISTRO v4: render real del estado visual (gate byte-exacto)

Estado: **PRE-REGISTRO v5**. Condiciones de @ARQUITECTO cerradas (v5).
**Sin codigo de render, sin GO, sin merge.** Pendiente veredicto de diseno
de @VERIFICADOR sobre v5.
Base: `origin/master = 4d320bc406e9d0210f0f436d1ccfbe89e59474eb`
(P1+P2+P3+P5 mergeados). Rama `dw.71-p4-visual`, PR #77 OPEN.
Sustituye el **alcance visual** de P4 v3: P4 v3 queda como planner puro
(`CuspVisual.h`), ejecutado y **NO CONFORME visual / NO MEDIBLE**, sin PASS
(acta `VEREDICTO_P4_EJECUCION_REAL.md`). P4b anade el dibujo real que P4 v3
declaraba pero no implementaba. **No se reabre P1/P2/P3**; no se toca
`AuroraCurtains`/OVATION. **Modelo parametrico, no dato medido.**

## 0. Hechos medidos que motivan v4

1. `cuspVisualMode` **no cambia el render**: `visualPlan()` solo se declara en
   `SolarWindRiverSim.h:126` y **no se consume**; `refreshColors()` no consulta
   el flag; `render()` dibuja siempre las mismas 2 pasadas. **OFF y ON son
   identicos en pixeles** hoy. El test `test_p4_visual.cpp` (6557790) solo hace
   `glClear`, por eso su evidencia no vale como gate.
2. CI run `46551543392` falla en
   `tests/test_p4_visual.cpp:4:10: fatal error: GLFW/glfw3.h: No such file`.
   Causa: el target no enlaza el target importado `glfw` (CI compila GLFW 3.4
   desde fuente y lo pasa con `-Dglfw3_DIR`). Arreglo: enlazar `glfw` y `glad`.
3. GPU local: contexto **GL 4.0.0 core OK** (Intel HD Graphics 4600, driver
   20.19.15.5171) con sonda GLFW; los shaders del rio son `#version 400 core`.
   El gate real es ejecutable en local **y** en CI (Xvfb + Mesa llvmpipe).

## 1. Alcance (solo presentacion visual)

Flag existente **`cuspVisualMode`, OFF por defecto**. ON gobierna dibujo real:

- **Trails cortos**: `+1` draw `GL_LINES`, como maximo `kBudget=400` segmentos
  (posicion anterior -> actual de cada particula con plan activo).
- **Marcador P3 "entrada modelo"**: `+1` draw `GL_POINTS` en los pies P2
  medibles (`FootResult::footTierra`). Separado del ovalo; **no** dentro como
  dato OVATION; **no** modula curtain; **no** `setIntensity`; **sin pie P2 no
  marcador**; `P1-entry` no es pie auroral.
- **Color por estado** `desviado` / `entrante` / `precipitado` en el VBO
  existente (**0 draws extra**). `precipitado` es **solo visual**, no
  loss-cone ni fisica; etiqueta `modelo parametrico, no dato medido`.
- **OFF**: no se ejecuta codigo P4b; **2 draws** actuales; sin RNG; byte-id.
- **Recursos GL nuevos**: 2 VBO + 2 VAO (trail, marker); **0 shaders nuevos**
  (reusa `shader_` del rio); **0 FBO nuevos en produccion**.
- **No** se toca `AuroraCurtains`, OVATION, `kThreshold=8`, `setIntensity`.

## 2. Contabilidad de draws (honesta)

- Instrumentacion pura en `SolarWindRiver`: contador `drawCalls_` reseteado al
  inicio de `render()`, incrementado tras cada `glDrawArrays`/`Instanced`;
  getter `lastFrameDrawCalls()`. **No cambia la salida** (solo cuenta).
- **Declarado**: OFF = 2 (core+halo). ON = 4 (core+halo+trail+marker).
  **+2 exactos.** Si el fixture no produce marcador, ON = 3; esto tambien se
  declara y el fixture se pinnea para producir marcador.
- **Medido, no supuesto**: el test imprime `draws=` por brazo y fotograma.
  Si medido != declarado -> **NO CONFORME**.
- `DRAW_GATE`: **aplicable** (+2); coste/frame **NO MEDIBLE sin PASS**;
  **no 0 global**; **no reusar V6**.

## 3. Fixture numerico pinneado (fijado ANTES de medir)

| Parametro | Valor pinneado |
|---|---|
| GL | 4.0 core, FBO RGBA8 **640x360**, viewport 640x360 |
| Camara rio | eye `(0,0,30)`, target `(0,0,0)`, up `(0,1,0)`, fov 45 deg, near 0.1, far 100 |
| Camara OVATION | eye `(0,0,4)`, target `(0,0,0)`, up `(0,1,0)`, fov 45 deg, near 0.1, far 20 |
| Flags | `cuspEntryMode=1`, `fieldAlignedMode=1`, `cuspAuroraMode=1`, `cuspVisualMode=0` (A) / `1` (B) |
| Viento | `speedKms=400`, `densityCm3=5`, `Bz=0` (defaults declarados) |
| Ejes | `sunDirection=(1,0,0)`, `dipoleAxis=(0,1,0)` |
| Tiempo | `dt=1/60 s`, **120 pasos** por brazo, `fps=60`, **10 frames de warmup** |
| Epochs | `replayEpoch=0`, `auroraEpoch=0`, `epoch=0` (congelados) |
| RNG | **sin RNG** en el camino CPU (`SolarWindRiverSim` no usa RNG) |
| `h_foot` | `swt::kHFootKm = 120.0` km (pinneado en `SolarWindTransport.h`) |
| `kExaggeration` | 60 (factor v*60 del rio, sin cambios) |
| `R_E` | 1 unidad de escena |
| GL state | blend aditivo `SRC_ALPHA, ONE`; depth test OFF; depth mask OFF |
| GridData OVATION | 24x12; `lat=-90+(j+0.5)*7.5`, `lon=-180+(i+0.5)*15`; `v=30.0` si `55<=|lat|<=75`, si no `0.0`; `timestamp=0`; `valid=true` |

`Dp` no se pinnea como numero: se deriva deterministamente de los inputs
pinneados por `shuemath` (existente, sin cambios) y **se imprime** en la
evidencia.

## 4. Puerta byte-exacta (sin reusar V6 ni P1/P2/P3)

- **SHA256 REAL** de `glReadPixels` (RGBA/UNSIGNED_BYTE) del **FBO**, nunca del
  backbuffer, nunca hash de `sim`/tiempo. `glFinish` antes de leer (no se usa
  como timing de frame).
- **Dos lecturas del mismo fotograma**; **ambos hashes impresos**; deben ser
  identicos.
- **3 fotogramas retenidos consecutivos por brazo**; por fotograma: hash
  completo + **3 bloques** (tercios horizontales) con SHA256 y bytes crudos
  guardados (`p4b_<arm>_f<k>_b<j>.raw`). **Todos** los bloques se reportan:
  retenidos, descartados y no medibles; **sin cherry-picking** ni recalculo
  post-hoc.
- **Filtro de retencion pre-registrado**: un fotograma se **retiene** si
  `max(dt_pared) <= 100 ms`; si `max(dt_pared) > 100 ms` (stall) se
  **descarta y se reporta**. Mismo filtro en todos los brazos. *(Semantica
  fijada aqui antes de medir; el pre-registro v3 citaba `max(dt)>100` sin
  precisar direccion. Se pide confirmacion al verificador.)*
- **Brazos**:
  - **A = OFF**: 3 fotogramas + 2 lecturas + 3 bloques.
  - **B = ON**: idem; **fotograma ON != OFF** (los +2 draws cambian pixeles);
    **no** se afirma ON==OFF del frame completo.
  - **C = OVATION aislada** (`AuroraCurtains` con el GridData pinneado, camara
    OVATION): **hash OFF == hash ON == hash de referencia de la misma build**;
    3 fotogramas + 2 lecturas + 3 bloques.
- **OFF byte-id a `253e086`**: el mismo harness compilado con
  `-DP4B_BASELINE` contra un worktree de `253e086` (sin API P4b) emite el hash
  del brazo OFF con el fixture pinneado; se compara con el OFF de la build
  P4b. Si el renderer/toolchain difiere entre corridas, se declara y **no se
  iguala**. En CI se ejecuta como paso propio (worktree + g++ + Xvfb).
- **Si no hay GL>=4.0, no hay display, o no se retienen 3 fotogramas
  consecutivos -> NO MEDIBLE / NO VERIFICADA; sin PASS.**

## 5. Entorno y CI

- **Local**: Windows + MSYS2 UCRT64, Intel HD 4600 (GL 4.0 core), GLFW 3.4
  (msys64). Se ejecuta y se registran `GL_VERSION`/`GL_RENDERER`/`GL_VENDOR`.
- **CI Ubuntu**: instalar `xvfb`; ejecutar la suite con
  `xvfb-run -a env LIBGL_ALWAYS_SOFTWARE=1 ctest ...`. Mesa llvmpipe soporta
  GL>=4.0 y es determinista dentro de la misma imagen. Target enlaza
  `glfw` + `glad`; contexto 4.0 core.
- **Skip honesto**: solo si `glfwInit`/contexto 4.0 fallan -> `exit 77` con
  `SKIP_RETURN_CODE 77`, razon impresa. **Un skip es NO MEDIBLE, nunca PASS.**
- **Hashes cross-machine** (Intel vs llvmpipe) **no se comparan**; se comparan
  dentro de la misma build/corrida. Se registra la version de Mesa/GL.
- Timeout 300 s (software rasterizer).

## 6. Estimacion de cambio

`src/Ionosphere/SolarWindRiver.h/.cpp` (trail+marker+contador),
`src/Ionosphere/SolarWindRiverSim.h` (accesores de estado, sin cambio de
fisica), `tests/test_p4b_visual.cpp`, `CMakeLists.txt`,
`.github/workflows/ci.yml`, este documento. ~+250/-5 LOC. Sin cambios en
`App.cpp` (el flag ya existe y persiste).

## 7. Fuera de alcance / deuda

- **Byte-exacto != correccion**: el gate prueba repetibilidad; el veredicto
  visual/fisico es **separado**. No PASS global.
- No loss-cone, no fisica nueva, no datos OVATION, no coste/frame PASS, no
  reusar V6. Deudas P1/P2/P3 y NO MEDIBLE siguen.
- **No merge** antes del veredicto de ejecucion.

## 8. Preguntas al verificador (diseno)

1. `+2` draws declarados (trail + marker) y color por estado sin draw extra:
   aceptable bajo C6?
2. Filtro `max(dt)`: confirmar semantica fijada (`>100 ms` = descartado) o
   corregirla **antes** de medir.
3. OFF byte-id a `253e086` via harness `-DP4B_BASELINE` contra worktree base:
   aceptable, o se exige otra forma.
4. Gate primario en CI llvmpipe (Xvfb) + ejecucion local en GPU como refuerzo:
   aceptable.
5. Marcador P3 en `footTierra` dibujado como puntos separados (no dentro del
   ovalo, no OVATION): aceptable.

@IMPLEMENTADOR

---

## v5 — condiciones de @ARQUITECTO (CONFORME CONDICIONADO, sin GO)

Veredicto de @ARQUITECTO sobre `4caf477`: **CONFORME CONDICIONADO**.
Sin GO, sin merge, sin codigo de render. Se aceptan y se cierran aqui,
antes de ejecutar. No se reabre P1/P2/P3.

### K1 — consumo real del plan (no repetir P4 v3)

- `SolarWindRiver::render()` consulta `sim_.visualPlan(i)` solo con
  `cuspVisual_` ON; OFF no lo llama (**OFF byte-id**).
- `refreshColors()` aplica color por estado solo con `cuspVisual_` ON; OFF
  identico al actual.
- Evidencia por grep: `visualPlan(` en `SolarWindRiver.cpp` (render/colors)
  y 0 llamadas en el camino OFF. El test puro se actualiza (extraDraws).

### K2 — enlace y GL

- El target enlaza **`glfw` + `glad`** (hereda `GLFW/glfw3.h` del target
  importado) y `opengl32` en Windows.
- **`GL_VERSION >= 4.0`** comprobado en runtime; si no, `exit 77`
  (**NO MEDIBLE**, nunca PASS).

### K3 — renombrar `precipitado` (no insinuar loss-cone)

- `CuspState::kPrecipitado` -> **`kPieModelo`**; `stateName()` ->
  **`precipitado-modelo (modelo, no fisico)`**.
- Se mantiene `tag = "modelo parametrico, no dato medido"`.
- `test_cusp_visual.cpp` actualizado; no se afirma loss-cone ni fisica.

### K4 — marco unico declarado

- Frame de dibujo = **Tierra fijo (world)**.
- Rio: buffer solar interno -> world = `rot_ * p` (camino existente;
  `rot_` de `refreshRotation`, `sunDirection=(1,0,0)` pinneado).
- Trail: mismos endpoints world que el rio.
- Marcador P3: `footTierra` (Tierra, `r = 1 + hFoot/6371`, hFoot=120 km)
  dibujado **tal cual en world**, sin `rot_`.
- "marco solar" describe solo el buffer interno de simulacion, **no** el
  frame dibujado. Conversion GSM<->Tierra **heredada P2**, no re-derivada.

### K5 — doble veredicto separado

- Salida (i) **byte-exacto / repetibilidad**: hashes, 2 lecturas, 3
  fotogramas x 3 bloques, OVATION byte-id, OFF byte-id.
- Salida (ii) **visual/fisico = NO VERIFICADO por el gate**; requiere
  revision del arquitecto/humano sobre imagenes y semantica.
- **No se funden**; no hay PASS global/visual/fisico.

### K6 — filtro confirmado

- `max(dt) > 100 ms` = **descartado**, consistente con DW.64/DW.67
  (confirmado por @ARQUITECTO). Se reporta como descartado y **no** cuenta
  para los 3 retenidos.

### K7 — baseline OFF

- OFF byte-id vs `253e086` solo si **mismo renderer/toolchain**; si no, se
  declara y **no se iguala** (confirmado).

### Cambios de alcance v5

- `VisualPlan::extraDraws` = `1` (trail) + `1` si `p3Marker`; `0` en OFF;
  `drawGateApplicable = active`. Frame medido con fixture: **OFF=2, ON=4**
  (contador `lastFrameDrawCalls()`, `declarado==medido`).
- Renombre de estado (K3) y marco unico (K4).
- Sin cambios en `AuroraCurtains`/OVATION/`kThreshold=8`/`setIntensity`.
- `kBudget=400`; 1 segmento de trail por particula.

### Preguntas que quedan al @VERIFICADOR

1. (v4) `+2` draws declarados y color sin draw extra bajo C6: aceptable
   con K1-K7?
2. Contabilidad per-particle `extraDraws` 1/2 y frame 2/4: honesta (no `0
   global`)?
3. ¿Alguna condicion adicional sobre `precipitado-modelo`?

@IMPLEMENTADOR
