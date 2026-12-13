# DW.8 PRERREGISTRO - C++: extraer la familia de interpolacion IDW de App.cpp

Materia: siguiente slice de descomposicion del monolito `src/App.cpp`
en el repo C++ (`valledemena/ionosphere-live-3d`), tras DW.7 cerrada en
`38ef6e3`. **Solo pre-registro: sin codigo de aplicacion tocado.**

## 0. Gobernanza

- el responsable del proyecto pidio expresamente recomendacion; GLM la emitio en el acta
  `0476`: opcion (a) C++ `App.cpp`, familia de interpolacion IDW de
  estaciones, registrada **como recomendacion**. el responsable del proyecto decidio aceptarla
  y abrir este pre-registro. Cadena: GLM recomienda a peticion, el responsable del proyecto
  decide, OpenCode pre-registra sin tocar codigo, GLM audita, OpenCode
  ejecuta tras acta + GO, GLM audita la ejecucion.
- Checklist consolidado del acta `0473` seccion 9 aplicado: NA=0 en el
  documento, bloque literal anatomizado, andamiaje justificado,
  grep PRE lineado, predicciones del POST congeladas aqui, anclajes
  re-medidos, anclaje dual, ferry, bundle y CI 2/2.

## 1. Change

- Baseline: `origin/master = 38ef6e345bdf25711f177c3ec0d6b5c0dd93c90b`
  (merge PR #19, estado tras DW.7).
- Rama: `dw.8-idw-extract`, creada desde la baseline. Head del
  pre-registro: el commit de este documento (se publica en el relay).
- Worktree limpio separado:
  `C:\Users\unknown\Desktop\ionosphere-dw8-cpp`. El workspace raiz no
  se usa (docs de handoff modificados).
- Familia IDW = **223 lineas en TRES segmentos no contiguos** de
  `src/App.cpp`:
  - S1 `570..631` (62 lineas): comentario + `giroInterpGrid` (575-631).
  - S2 `646..705` (60 lineas): comentario + `radioInterpGrid` (650-705).
  - S3 `707..807` (101 lineas): comentario + `interpLayerProfiles`
    (714-807), incluye la lambda local `medOf` (726-735).
- **Entre S1 y S2 queda intacto** `HelpMarker` (633-644, UI ImGui): no
  es IDW y no se toca. `interpLayerProfiles` empieza en 707 (el blank
  706 se conserva separando).
- Se retiran `570..632`, `646..706` y `707..808` (63+61+102 = 226
  lineas: cada bloque mas su blank adyacente). Queda un unico blank
  entre cada vecino.
- Se mueven literalmente las 223 lineas a `src/Utils/IdwInterp.h`
  (los tres segmentos, en ese orden, separados por un blank).
- Se anade **una** linea `#include "Utils/IdwInterp.h"` tras la linea 2
  (`#include "Utils/FieldFormat.h"`), nueva linea 3.
- Sin ninguna otra edicion en `App.cpp`.

## 2. Andamiaje enumerado (regla del acta 0465 seccion 2)

`src/Utils/IdwInterp.h` queda con **H = 223 + S**, con S=13 (ERRATA D2):

```
  1 [guarda]:  #pragma once
  2 [blank]
  3 [include]: #include <algorithm>      (std::sort)
  4 [include]: #include <cmath>          (sqrtf, isfinite, sqrt)
  5 [include]: #include <vector>
  6 [include]: #include <glm/glm.hpp>    (glm::vec3)
  7 [include]: "Data/GiroAdapter.h"      (struct StationSample)
  8 [include]: "Data/RadioPropagationAdapter.h"  (stationValue, linea 88)
  9 [include]: "Ionosphere/GridLayer.h"  (struct GridData)
 10 [include]: "Ionosphere/LayerProfile.h" (LayerProfile, sanitizeB0/B1,
                                          usableFo, havDeg, smoothstep,
                                          dayOfYear, modelFoF2/HmF2)
 11 [include]: "Ionosphere/DensityVolume.h" (densityDir, linea 60)
 12 [include]: "Utils/GiroHelpers.h" (giroValueOf, linea 40)
 13 [blank]
 14..  [S1 62 lineas = App.cpp 570..631, byte-identicas]
  +1 blank
  [S2 60 lineas = App.cpp 646..705, byte-identicas]
  +1 blank
  [S3 101 lineas = App.cpp 707..807, byte-identicas]
```

Justificacion: cada include es dependencia DIRECTA del bloque movido,
verificada por ejecucion (`git grep -w`): las funciones auxiliares
`sanitizeB0/B1`, `usableFo`, `havDeg`, `smoothstep`, `dayOfYear`,
`modelFoF2/HmF2` son `inline` en `LayerProfile.h`; `densityDir` es
`inline` en `DensityVolume.h`; `stationValue` es metodo de
`RadioPropagationAdapter` (header); `giroValueOf` vive en
`Utils/GiroHelpers.h` (linea 40) y es dependencia directa: se incluye
**como decimo include** del esqueleto (ERRATA D2). Ninguno de los otros
9 lo aporta transitivamente (GiroAdapter.h solo incluye headers std):
sin este include el header NO compila. `static` se conserva: un solo includer (`App.cpp`).
Nota de higiene permanente (acta 0461 seccion 5): si un segundo fichero
llega a incluir el header, decidir `inline` o namespace.

## 3. Diffstat esperado

- `src/App.cpp`: **+1 / -226** exacto (include anadido; 63+61+102
  lineas retiradas). Cualquier otra edicion: fallo.
- `src/Utils/IdwInterp.h`: **+H / -0**, con H = 223 + 13 + 2 blanks
  separadores entre segmentos = **238 lineas** (los dos
  blanks separadores quedan admitidos, como en la serie). Cada linea enumerada en `04-header-enumerado.txt`.
- `docs/DW.8-PRERREGISTRO.md`: +N / -0 (N se declara en el relay).
- PR acumulado desde `38ef6e3`: **3 ficheros, +(161+1+238)/-226 = +400/-226**.

## 4. Cierre grep por simbolo y predicciones del POST

PRE (`38ef6e3`), `git grep -n -w <simbolo> -- src tests`:

- `giroInterpGrid`: 11 lineas (def 575; comentarios 373 y 707; usos
  2439, 2545, 2546, 4108 en App.cpp; 4 lineas en HFTraceLayer.h
  que son comentarios).
- `radioInterpGrid`: 6 lineas (def 650; usos 2449, 2547, 4125 en
  App.cpp; 2 en HFTraceLayer.h, comentarios).
- `interpLayerProfiles`: 4 lineas (def 714; uso 2619 en App.cpp;
  1 en VolumeBuildKey.h y 1 en tests/test_model_foF2.cpp, ambos
  comentarios).

Predicciones lineadas del POST fijadas ANTES de ver la evidencia: el
cuerpo de los tres segmentos se mueve byte-identico al header; las
**definiciones** desaparecen de `App.cpp` y aparecen en `IdwInterp.h`;
los **comentarios y usos** de `App.cpp` se desplazan: -63 para todo lo
posterior a 632 y -61 adicional para lo posterior a 706 regla
INCOMPLETA, sustituida por la de abajo. En particular:

**Regla completa de desplazamiento (ERRATA acta `0477` D1)**: +1 si
L>2 (include en linea 3); -63 si L>632 (S1); -61 adicional si L>706
(S2); -102 adicional si L>808 (S3). Los 8 usos son >808: **neto -225**.
Predicciones CORREGIDAS (el borrador `4c1cdf0` estaba +101 en cada una):

- Uso `giroInterpGrid` 2439 -> **2214**; 2545 -> **2320**; 2546 ->
  **2321**; 4108 -> **3883**.
- Uso `radioInterpGrid` 2449 -> **2224**; 2547 -> **2322**; 4125 ->
  **3900**.
- Uso `interpLayerProfiles` 2619 -> **2394**.
- Invariantes congelados: `HelpMarker` 633..644 -> **571..582**;
  comentario 373 -> **374** (solo +1); comentario 809 -> **584**;
  las definiciones 575/650/714 y el comentario 707 migran al header;
  `#include "Utils/IdwInterp.h"` es la nueva linea 3 de `App.cpp`.
- Totales por simbolo sin cambio (11/6/4), 0 usos nuevos en tests.

La evidencia muestra el listado completo lineado pre/post con tabla
prediccion/observado y el desglose de comentarios frente a usos.

## 5. Anclajes re-medidos (baseline `38ef6e3`, worktree limpio)

- Configure rc=0; `cmake --build build --parallel 4`: **rc=0 (290
  pasos)**.
- `ctest --test-dir build --output-on-failure`: **rc=0, 100% passed
  out of 54, sin skipped** (fixtures ebro gitignored copiados al
  worktree, fuera del commit).
- `ctest -N`: **54**.
- Anclaje dual C++ (acta `0463` seccion 2), exigido sin cambio: local
  54/54 con fixtures; CI 53 passed + 1 skipped (`ebro_parse`, exit
  77). 54 slots / 0 fallos. No se reutiliza el 48/461/0 web.
- CI del repo C++ (`ci.yml`): dos jobs (`ctest` y ThreadSanitizer). PR
  con 2/2 success y ademas CI del push a master.

## 6. Evidencia y entrega

Ferry `to-glm/files/DW.8/` con: `01-grep-pre.txt`, `02-grep-post.txt`,
`03-bloque-byte-identico.txt`, `04-header-enumerado.txt`,
`05-numstat.txt`, `06-head.txt`, `07-predicciones-post.txt`,
`08-build.txt`, `09-ctest.txt`, `10-status.txt`, `MANIFEST.md`,
`SHA256SUMS` (11 entradas, 11/11 OK, convencion acta `0466` seccion 3).

Bundle delta `38ef6e3..<head del change>` con sha256 publicado y
verificado con `git bundle verify`. El ferry `01..10` y el bundle de
ejecucion se entregan **con la fase de ejecucion**, como en DW.6 y
DW.7 (el `02-grep-post` solo puede existir tras ejecutar). Con este
pre-registro se entrega en el relay el bundle delta del propio
pre-registro `38ef6e3..<head>` (ERRATA D3).

PR a `master` con el checklist completo; rama conservada; **sin amend
ni force-push** (regla del acta `0455`).

## 7. Gate

1. GLM emite acta de conformidad sobre el head del pre-registro.
2. el responsable del proyecto da GO para ejecutar el slice.
3. OpenCode ejecuta, mide anclajes, cierra grep, genera bundle y ferry.
4. GLM emite acta de conformidad de ejecucion.
5. el responsable del proyecto da GO para el PR y el merge a master (protegido) con CI 2/2.

Sin ejecucion de codigo antes de los puntos 1 y 2.


## 9. Errata de pre-registro (commit adicional, regla del acta `0455`)

El head `4c1cdf0` fue dictaminado **NO FAVORABLE** por el acta `0477`
(2 defectos materiales D1/D2 y entrega no materializada D3). Este
commit corrige sin amend ni force-push, conservando `4c1cdf0`:

1. **D1**: regla completa (+1/-63/-61/-102, neto -225), 8 predicciones
   correctas e invariantes (`HelpMarker` 571..582, comentario 374,
   comentario 809->584).
2. **D2**: decimo include `Utils/GiroHelpers.h`, S=13, H=238,
   `IdwInterp.h +238/-0`, PR +400/-226, `stationValue` en linea 88.
3. **D3**: ferry y bundle declarados como entregas de la fase de
   ejecucion (precedente DW.6/DW.7); bundle del pre-registro entregado
   en el relay.
