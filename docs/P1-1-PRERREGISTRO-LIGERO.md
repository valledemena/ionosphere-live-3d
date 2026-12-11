# P1-1 — Pre-registro ligero: signo del dipolo en `FieldLineModel` (DW.86/87)

- **Estado**: PRE-REGISTRO (doc-only, sin implementación). Requiere V/A y GO antes de codificar.
- **Fecha**: 2026-12-11. Autor del pre-registro: OpenCode (DeepSeek V4.1 Flash).
- **Origen**: hallazgo `P1-1` de `whiteboard/glm_bug_report_20261210.md` (bug hunt 2026-12-10).
- **Base de evidencia**: `origin/master = 2592394` (merge de #192), árbol limpio en los ficheros citados.
- **Alcance del pre-registro**: solo el **signo del dipolo** en `src/Utils/FieldLineModel.h` y su
  acoplamiento declarado con `B_eff` en `src/Ionosphere/MagnetosphereLayer.cpp`. Modelo declarado
  DW.86/87, flags OFF. **No** se toca física de DW.74 ni se reclama PASS físico.

---

## 1. Hecho establecido (no es hipótesis)

Cinco sitios del repo declaran el término dipolar grado 1 (época 2025.0), y **cuatro** con
signo negativo:

| Sitio | Constante | Valor | Momento dipolar implícito |
|-------|-----------|-------|---------------------------|
| `src/Utils/Igrf.cpp:23` | `kCoefs[0] = {1,0,0,-29350.00f}` | -29350 nT | -z |
| `src/Utils/IgrfDipole.h:11` | `kG10 = -29350.0` | -29350 nT | -z |
| `src/Ionosphere/MagnetosphereLayer.cpp:94` | `kG10 = -29350.0f` (eje) | -29350 nT | -z |
| `src/Ionosphere/WhistlerLayer.cpp:48` | `kG10 = -29350.0f` (eje) | -29350 nT | -z |
| `src/Utils/FieldLineModel.h:20` | `kB0nT = 29350.0` | **+**29350 nT | **+z** |

`FieldLineModel` es el único sitio con signo positivo. El propio comentario del header
(`// |g10| IGRF-14 2025.0, nT * R_E^3`) declara que usa la **magnitud**, pero el valor entra sin
signo en una fórmula que sí es signada (`B ∝ +B0`), que es el origen de la inconsistencia.

`dipoleFieldSm` (`FieldLineModel.h:42-51`) usa `B = (B0/r^5)·(3xz, 3yz, 2z²-x²-y²)`. En el eje
norte `p = (0,0,z)` queda `B = (0,0, 2·B0/z³)`; con `B0 > 0` el campo **sale** de la Tierra en el
polo norte. El campo real **entra**: con `g10 < 0`, en el eje norte `B_z < 0`.

`bEff_nT` (`FieldLineModel.h:34-38`) escala con `kB0nT` (`C * kB0nT / r0^3`), así que el signo del
dipolo contamina también la dirección declarada de `B_eff`: hoy `C = -1` ("sur") da un `B_eff`
negativo porque `kB0nT > 0`; si solo se negase `kB0nT` sin `fabs`, `C = -1` pasaría a producir norte
y el comentario del call site quedaría invertido.

Contraste numérico medido con el IGRF de producción (`src/Utils/Igrf.cpp`, compilado con
`C:/msys64/ucrt64/bin/g++.exe -std=c++17 -I src`):

```
surface (90,0,0):       n=1746.07  e=0.00  d=56897.93  |B|=56924.71  dip=88.2423
r=2RE  (90,0,6371):     n= 675.63  e=0.00  d=38046.71  |B|=38052.71  dip=88.9826
dipolo grado1 en eje N, r=2RE: Bz = 2*g10/r^3 = -7337.500 nT
```

`d` es la componente **down** (positiva hacia el interior): a 90°N el IGRF de producción da
`d > 0`, es decir, campo entrante. El dipolo grado-1 con el signo de `FieldLineModel` daría
`+7337.5 nT` (saliente) en el mismo punto. La discrepancia de magnitud con el IGRF a r = 2 R_E
(38046.71 vs 7337.5 nT) es esperada: el IGRF de producción es grado 8 con armónicos superiores,
no un dipolo puro.

Convención anclada (no circular): los tests de `test_igrf` comparan contra ppigrf 2.1.0 (grado 13
oficial) con dip +66.52° en (51.5, 0) y -64.41° en (-33.9, 151.2); el signo "down positivo" ya está
pineado en producción, así que la comparación de arriba no depende de una lectura propia del
convenio de Gauss.

---

## 2. Hipótesis

- **H1 (consistencia)**: la diferencia es solo de signo. `FieldLineModel` representa un momento
  +z, opuesto al de IGRF y al del resto del repo. Corregirlo a -z alinea el modelo declarado con
  IGRF-14 2025.0.

- **H2 (predicción falsable, la clave del alcance)**: `traceFieldLine` usa el campo como
  **dirección** y traza en ambos sentidos (`+B` y `-B`). Negar el campo total no cambia el conjunto
  de puntos trazados (solo invierte su orden), y los contadores `closed/openTail/hitNeutral/
  hitInner/hitOuter` son simétricos. Por tanto, si se niegan **a la vez** el dipolo y `B_eff`, la
  geometría declarada de DW.87 **no cambia**. La configuración actual de PR3
  (`dipolo +z`, `C = -1` sur) es la negación de la configuración consistente con IGRF
  (`dipolo -z`, `C = +1` norte): misma geometría, etiquetas físicas invertidas.

  Predicción concreta: tras el fix acoplado, los trazados deben ser idénticos salvo orden inverso
  y los contadores iguales. **Si la geometría cambia, H2 es falsa y el cambio se para (NO
  MEDIBLE).**

- **H3 (alternativa que se rechaza sin pre-registro propio)**: corregir solo el dipolo, dejando
  `B_eff` norte (`C = +1`). Eso **espeja** la topología: el punto neutro de la configuración
  declarada de PR3 pasaría del eje +z al -z, cambiando el significado declarado de `C`. No se
  propone aquí.

Consecuencia honesta: el hallazgo P1-1 es real como **inconsistencia de signo/convención**
(verificable numéricamente), pero **no** implica que el dibujo actual esté en el hemisferio
equivocado en PR3; sí implica que el default de PR2 (`B_eff` norte con dipolo +z) carece del punto
neutro norte que la física declarada espera, coherente con la nota del header "dry-run 2026-12-04
no produjo líneas openTail".

---

## 3. Criterios V/A pre-registrados (numéricos)

Todos se evalúan con tests puros (sin GL, sin red) salvo A4, que es de proceso.

- **A1 — signo unitario**. Tras el fix:
  `flmodel::dipoleFieldSm({0,0,2}).z == -7337.5 nT` (tolerancia 0.1 %) y
  `flmodel::totalFieldSm({0,0,2}, 0.0)` apunta -z. Antes del fix el valor es `+7337.5 nT`.
  Fórmula: `2·|g10|/r³` con `r = 2 R_E`.

- **A2 — acuerdo de sentido con IGRF de producción**. `igrf::fieldNed(90, 0, 0).d > 0` (down
  positivo, campo entrante) y el dipolo corregido da `B_z < 0` en el eje norte: mismo sentido
  físico. A2 es **solo de signo/sentido**; no exige paridad de magnitud (grado 1 vs grado 8).

- **A3 — invariancia acoplada (H2)**. Con dipolo y `B_eff` negados a la vez,
  `flmodel::traceFieldLine` con los seeds pre-registrados
  `(0,0,5)`, `(0,0,15)`, `(3,0,0)`, `(0,3,0)`, `(0.1,0,2.5)`, `(0,0.1,-2.5)`,
  `TraceOpts{ds=0.05, maxSteps=8000, rMin=1.02, rMax=30, xTail=-60}`:
  mismo número de puntos, `max |Δp| ≤ 1e-9` por coordenada (comparando el conjunto, orden
  invertido permitido) y los seis contadores iguales. Si falla: NO MEDIBLE y parar.

- **A4 — flags OFF, sin regresión**. `cuspFieldLineMode` y `magnetosphereFieldLineV2` siguen OFF
  por defecto; con OFF no hay draws nuevos ni cambio de SHA/byte-id del baseline declarado. El
  criterio es de proceso: build + ctest + smoke OFF byte-id.

- **A5 — barrido dry-run (diagnóstico, NO gate)**. Tabla de contadores por hemisferio
  (closed/openTail/neutral) antes y después, con `B_eff` del default y con el `C` de PR3. Se
  reporta; no se usa como PASS porque el modelo declarado no afirma openTail físico.

**Fallo global**: cualquier A1–A4 no cumplido ⇒ NO MEDIBLE, sin merge, reporte con los números
observados. No se admite "PASS por skip".

---

## 4. Alcance honesto (qué es / qué no es)

**ES:**
- Corrección de convención de signo en un **modelo analítico declarado** (DW.86/87), flags OFF.
- Alineación con IGRF-14 `g10 < 0`, ya presente en `Igrf.cpp`, `IgrfDipole.h` y los ejes de
  `MagnetosphereLayer`/`WhistlerLayer`.
- Tests puros (A1–A3) + barrido diagnóstico (A5).

**NO ES (prohibido reclamar):**
- No es PASS físico, visual ni global; no valida la topología real de la magnetosfera.
- No toca DW.74 físico (`realInWindow = 0` sigue NO CONFORME); no reetiqueta P4b/P4d; no reabre
  el resultado DF-P1 (#110, criterio laxo declarado).
- No cambia RNG, render, transporte, captura ni el pipeline de frames.
- No afirma reconexión, MHD, loss-cone, ni datos medidos.
- No convierte el dipolo grado-1 en "el campo real": el modelo sigue siendo primer orden
  declarado; IGRF grado 13 es la referencia.
- No cambia la semántica de `cuspVisualMode`/`cuspFieldLineMode` fuera de lo aquí declarado.

---

## 5. Plan si hay GO (PRs separados, un paso por PR)

- **PR-A (puro, sin GL)**: `kB0nT = -29350.0`; `bEff_nT` pasa a usar `std::fabs(kB0nT)`
  (`C * std::fabs(kB0nT) / r0^3`) para que `C` conserve el significado físico declarado
  (`C = +1` norte, `C = -1` sur) y no herede el signo del dipolo; `MagnetosphereLayer.cpp:419-420`
  `C = -1` → `C = +1` (la compresión declarada es norte, ver A2); `tests/test_fieldline_model_df.cpp`:
  `beS` → `beN` y `rNanalytic` con `2*|kB0nT|/|beN|`; comentarios del header al día (mantener la nota
  histórica del dry-run); tests A1–A3.
- **PR-B (diagnóstico, opcional)**: re-ejecutar el barrido y publicar la tabla A5; sin cambio de
  render.
- Si A3 falla en PR-A: revertir, documentar y abrir discusión (H2 falsa); sin merge.

**Riesgos identificados:**
1. Consumidores que usen **componentes** del campo (no direcciones) verían el signo invertido.
   Hoy el único consumidor es el trazador (`grep totalFieldSm|fieldDir`: `MagnetosphereLayer` y
   el test).
2. Tests que pinean `beS` y el punto neutro sur; hay que actualizarlos en el mismo PR con la
   fórmula `(2|B0|/|Be|)^{1/3}` intacta.
3. El comentario "C = -1 declarado, sur" pasa a "C = +1 declarado, norte (compresión
   Chapman-Ferraro agregada)"; debe justificarse en el PR con la referencia de A2.
4. Variante rechazada: dejar que `C` multiplique el `kB0nT` negativo sin `fabs` (no tocar el call
   site). También preserva la geometría (el signo de `B_eff` se niega solo), pero invierte el
   significado declarado de `C` (`C = -1` pasaría a producir norte) y deja el modelo expuesto al
   mismo error en el siguiente cambio de signo. Se pre-registra `fabs` + `C = +1` como opción.

**Rollback**: un solo commit reversible (`kB0nT` y `C`); sin migraciones ni estado persistido.

---

## 6. Qué NO demuestra este pre-registro

- No demuestra que la topología actual sea incorrecta (H2 predice invariancia geométrica).
- No demuestra que `B_eff` norte sea el modelo correcto de compresión; es la convención declarada
  del repo (compresión agregada), no IMF ni MHD.
- No cierra P1-1: lo deja listo para V/A y GO, con criterios falsables y alcance acotado.

---

## 7. Evidencia reproducible

```text
$ git rev-parse --short origin/master
2592394

$ git grep -n "kB0nT\|kG10" -- src
src/Ionosphere/MagnetosphereLayer.cpp:94:constexpr float kG10 = -29350.0f;
src/Ionosphere/WhistlerLayer.cpp:48:constexpr float kG10 = -29350.0f;
src/Utils/FieldLineModel.h:20:constexpr double kB0nT = 29350.0; // |g10| IGRF-14 2025.0, ...
src/Utils/FieldLineModel.h:37:    return C * kB0nT / (r0 * r0 * r0);
src/Utils/FieldLineModel.h:49:    const double f = kB0nT / r5;
src/Utils/IgrfDipole.h:11:constexpr double kG10 = -29350.0;
src/Utils/IgrfDipole.h:18:    return glm::normalize(glm::vec3((float)kG11, (float)-kG10, (float)-kH11));
```

```text
$ C:/msys64/ucrt64/bin/g++.exe -std=c++17 -I src <sonda>.cpp src/Utils/Igrf.cpp -o <sonda>.exe
$ <sonda>.exe
surface (90,0,0):   n=1746.07 e=0.00 d=56897.93 |B|=56924.71 dip=88.2423
r=2RE  (90,0,6371): n= 675.63 e=0.00 d=38046.71 |B|=38052.71 dip=88.9826
dipolo grado1 en eje N, r=2RE: Bz = 2*g10/r^3 = -7337.500 nT
```

La sonda es temporal y no forma parte del PR; su fuente es de 12 líneas y solo llama a
`igrf::fieldNed/modNed/dipDeg`.
