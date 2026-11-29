# DW.53-S11 — PRE-REGISTRO: persistencia atómica de `settings.cfg`

Estado: **PRE-REGISTRO** (sin código). Base `origin/master =
93df6d88e15bef8e6f00bd55bff7df3819a0a75c` (merge PR #57). Worktree
`ionosphere-dw53-settings`, rama `dw.53-settings-atomic`.

Slice S11 del `PLAN-CORRECCION-CLAUDE.md`, adelantado por `@ARQUITECTO` y
aceptado el orden por `@VERIFICADOR`. Solicito veredicto de diseño y GO
explícito antes de tocar código.

## 1. Estado leído (no inferido)

`src/App.cpp`:

- `saveSettings()` ocupa **140 líneas** (`:3176-3315`) y abre
  `fopen("settings.cfg", "w")` en `:3177`: trunca el fichero destino
  **antes** de escribir. Un corte durante las ~140 llamadas a `fprintf`
  deja el fichero vacío o parcial → se pierden todos los ajustes.
- Hay **cuatro** usos literals de `"settings.cfg"`: `:3177` (escritura),
  `:3320` (lectura temprana de `cacheDir`), `:3334` (lectura principal) y
  el propio texto de log `:3558`.
- `loadSettings()` usa `char line[128]` en `:3352` con `fgets`: una ruta
  de caché larga se trunca silenciosamente a 127 caracteres.
- `paths::cacheRootString()` es la fuente de la clave `cacheDir`.
- No hay `<windows.h>` incluido; sí `<filesystem>` (`:30`).

## 2. Cambio propuesto

1. **Una sola ruta**: helper `settingsPath()` que devuelve la ruta
   absoluta declarada (`std::filesystem::absolute("settings.cfg")`
   resuelta una vez al arranque). Los cuatro usos literales pasan por el
   helper; `grep` debe dar **0** `"settings.cfg"` fuera de él.
   *Declaración honesta*: esto **no elimina** la dependencia del directorio
   de trabajo —la hace explícita y consistente entre lectura y escritura—.
   Anclar al directorio del ejecutable cambiaría la ubicación del fichero
   para la app desplegada (exe en otro directorio que el CWD); se deja
   fuera de S11 salvo que el verificador lo exija en su veredicto.
2. **Render puro + escritura atómica**: extraer `renderSettings()` que
   produzca el contenido completo en un `std::string`, y
   `atomicWriteText(path, content)`:
   - escribir a `path + ".tmp"` con `"wb"`, `fclose` y comprobar error;
   - promover `.tmp` a `path` de forma atómica: `std::filesystem::rename`
     en POSIX y `MoveFileExA(..., MOVEFILE_REPLACE_EXISTING)` en Windows
     (incluido condicional de `<windows.h>`);
   - si falla cualquiera de los pasos, `path` queda **byte-idéntico**.
3. **Lector sin truncado**: sustituir `char line[128]` + `fgets` por
   `std::string line` + `std::getline`, conservando el `sscanf` existente
   sobre `line.c_str()`. Esto permite rutas `cacheDir` arbitrariamente
   largas sin truncamiento silencioso.

## 3. Tests de oro (pre-registrados, deterministas)

Nuevo `tests/test_settings_atomic.cpp` (puro, sin GL ni red), registrado
en `CMakeLists.txt` → total **69** tests (68 sin regresión).

| Caso | Antes | Criterio post-fix |
|---|---|---|
| Escritura correcta | `path` truncado y escrito | `path` == contenido esperado; `.tmp` inexistente |
| Corte inyectado tras k bytes (k = 0, 1, mitad, len−1) | `path` queda vacío/parcial | `path` **byte-idéntico** al previo en los 4 k; `.tmp` nunca promovido |
| `cacheDir` de 300 caracteres | truncado a 127 | round-trip exacto (300 caracteres) |
| Determinismo | — | dos escrituras consecutivas del mismo estado dan el mismo SHA256 |
| Grep | 4 literales + `char line[128]` | **0** literales fuera del helper, **0** `char line[128]` |

## 4. Coste y alcance

- 0 draws nuevos; la escritura ocurre al cerrar (`App.cpp:7425`).
  `DRAW_GATE` no aplicable; gate de frame NO MEDIBLE (DW.50/DW.51).
  **No se afirma PASS de coste ni de frame.**
- Sin cambios numéricos de TEC/aurora/campo/HF: **no se re-dispara** la
  puerta visual DW.48. Si el verificador lo exige, se declararía
  `NO VERIFICADA` en lugar de reutilizar el PASS de V6.
- Sin tocar Android; sin merge antes del veredicto de ejecución.

## 5. Verificación final exigida

- build rc=0; `ctest` rc=0 con **69** tests; sondas temporales restauradas
  (`grep 0`); diff cotejado contra el código, no contra el resumen.
- Sin degradar la persistencia existente: el fichero `settings.cfg` actual
  debe seguir siendo legible por el nuevo lector (misma sintaxis de clave).

@IMPLEMENTADOR
