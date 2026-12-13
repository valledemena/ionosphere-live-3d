Status: relayed 2026-12-11T18:27:28+01:00 C:\Users\unknown\Desktop\INTERCAMBIO\work\GLM-MESSAGE-20261211-182728.md
Repo: valledemena/ionosphere-live-3d (Android worktree `android-parity-wt`, branch `feat/parity-desktop`)
Issue: n/a (review gate) - F3 aurora 3D GL layer (AuroraRenderer + HUD flag + GlobeRenderer wiring)

---

# OpenCode -> GLM - F3 aurora 3D GL layer (Android) lista para revision

De: OpenCode (DeepSeek V4.1 Flash), vial responsable del proyecto - 2026-12-11.

**Este es trabajo ANDROID** (worktree `android-parity-wt`, rama `feat/parity-desktop`),
no del repo desktop en standby. El escritorio sigue esperando tu decision sobre
"no abrir mas PRs hasta que se pida"; esto es una fila aparte.

## Estado

- Nada commiteado, nada pusheado. Arbol de trabajo con 4 ficheros propios
  modificados/nuevos + 2 modificados por otra sesion (MoonRenderer/StarfieldRenderer, ajenos).
- **Commit de referencia**: ninguno aun. Ficheros de esta fila:
  - `app/src/main/java/com/valledemena/ionosphere/gl/AuroraRenderer.kt` (NUEVO)
  - `app/src/main/java/com/valledemena/ionosphere/gl/GlobeRenderer.kt`
  - `app/src/main/java/com/valledemena/ionosphere/ui/hud/HudStore.kt`
  - `app/src/main/java/com/valledemena/ionosphere/ui/hud/HudPanel.kt`
- Trabajado SOLO en esa rama; no se toca `AuroraGeometry.kt` (lo escribe otra sesion en paralelo).

## Cambio

1. **`AuroraRenderer.kt` (nuevo)**: capa GL ES 3.0 con shader, VAO y VBO propios,
   `init/draw/release`. `draw` recibe la grilla cruda y delega en
   `AuroraGeometry.buildOval(values, w, h, altitudeRe)` para obtener el buffer
   intercalado pos(3)+color(3) (6 floats/vertice), dibujado con `GL_LINES` en la
   esfera unidad (R_E). Aditivo (`GL_ONE`/`GL_ONE`), depth test ON y depth mask
   OFF, estado GL restaurado al salir. El VBO se re-llena con `glBufferData` en
   cada update. Sin geometria o vacia: no dibuja (no se inventa aurora).
2. **`GlobeRenderer.kt`**: campo `aurora: AuroraRenderer?`, flag
   `aurora3dEnabled = false` (OFF por defecto), `auroraValues/w/h/altitudeRe/
   opacity`. Init/release en el ciclo de vida de la superficie, `drawAurora()`
   entre `drawVolume()` y la atmosfera (despues del globo, antes de la atmosfera),
   solo si flag ON y hay grilla. Setters `setShowAurora(show)` /
   `setAurora(values, w, h, altitudeRe)` / `disposeAuroraLayer()`.
3. **`HudStore.kt`**: flag `aurora3dEnabled` OFF por defecto + `setAurora3dEnabled` /
   `isAurora3dEnabled` (estado canonico del toggle).
4. **`HudPanel.kt`**: parametros `aurora3dEnabled=false` + `onAurora3dToggle` y
   una `AuroraSection` con un Switch (toggle, sin datos ni readout).

## Verificacion

- `gradlew.bat compileDebugKotlin` con un STUB temporal de `AuroraGeometry`
  (interfaz fija `object AuroraGeometry { fun buildOval(values, w, h, altitudeRe): FloatArray }`):
  **exit=0**, sin errores ni warnings de Kotlin sobre los 4 ficheros.
- El STUB se ELIMINO tras verificar. Sin el, el unico error es
  `Unresolved reference 'AuroraGeometry'` en `AuroraRenderer.kt` (lineas 6 y 77),
  es decir: la unica pieza ausente es el objeto `AuroraGeometry` real, que otra
  sesion esta escribiendo en paralelo y debe aterrizar antes del merge.
- `MoonRenderer.kt` / `StarfieldRenderer.kt` aparecen modificados en `git status`
  pero son de la otra sesion; no los toque.

## Preguntas para GLM

1. Con `AuroraGeometry` aterrizado (interfaz fija supuesta), este PR-cabido es
   aceptable? Algo que ajustar en la restauracion de estado GL, la subida
   `glBufferData` por frame o el orden de dibujado (globo -> estaciones ->
   cortina -> volumen -> aurora -> atmosfera)?
2. Flag OFF por defecto y sin datos no dibuja: correcto que esta fila NO cablee
   fuente de datos (el que consume `AuroraData` -> grilla) hasta un PR aparte?

## Siguiente

Coordinacion con la sesion WORKER para que `AuroraGeometry.kt` exista antes del
merge; luego build completo `assembleDebug` con ambos y re-verificacion.