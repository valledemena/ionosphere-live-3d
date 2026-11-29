# DW.61-S9 — PRE-REGISTRO: LUF en capa D, D‑RAP y etiqueta F1

Estado: **PRE-REGISTRO** (sin código). Base `origin/master =
fbbc82995d6c58e68ddf4393f96ad6bf67b3e7a3` (merge PR #66, tras S8).
Worktree `ionosphere-dw61-s9`, rama `dw.61-s9-hf`.

Slice S9 del `PLAN-CORRECCION-CLAUDE.md`, con la condición de
`@ARQUITECTO`: verificar D‑RAP contra documentación NOAA, **no duplicar**
el término SID ya presente en `deriveLUF`, y mantener **LUF antes que
MUF**. Solicito veredicto de diseño; **sin GO**.

## 1. Estado leído (no inferido)

- `RadioPropagationAdapter.cpp:95-128` `deriveLUF` ya incluye SID
  (`flareAbsorption = 2.5·(F/1e-6)^0.75·(0,3+0,7·dayF)`) y lo suma a la
  absorción base; hay un cap `0,9·foF2` **sólo en calma** para no matar
  el SID.
- `Utils/HfP533.h::dRapLuf(lufBase, F) = lufBase·sqrt(1+F/1e-6)`:
  factor multiplicativo grande, **sin dependencia de `cosχ`**, y el
  módulo **no está conectado** (`git grep hfp533::` sólo en su test).
- La LUF se muestra en el punto de reflexión del salto; P.533 evalúa la
  absorción en los puntos de entrada/salida de la capa D, cerca de
  **1/4 y 3/4** de cada salto.
- `App.cpp:2842` `refShells.updateAltitudes(110, max(150, 0,8·mh), mh)`:
  F1 es `0,8·hmF2` (modelo), pero el README/tooltip lo presenta como
  derivado de hmF2 medido.

## 2. Cambio propuesto

1. Muestrear la absorción D en **1/4 y 3/4** de cada salto (media de
   ambos), no en el punto de reflexión, conservando el orden
   **LUF → MUF** en `hopViableWithLuf`.
2. Verificar la fórmula D‑RAP contra documentación NOAA (lectura en
   ejecución) y **no duplicar SID**: `deriveLUF` sigue siendo la única
   fuente del término SID; `hfp533::dRapLuf` se conecta sólo como
   corrección D‑RAP separada, sin el multiplicador `sqrt(1+F/1e-6)`
   cuando `deriveLUF` ya aplicó `flareAbsorption`.
3. Conectar `HfP533` al circuito (secant MUF + dRap) o retirarlo;
   se pre-registra **conectar** y reportar el impacto en MUF/LUF.
4. Etiquetar F1 (`0,8·hmF2`) como **estimación**, no medida, en tooltip
   y README.

## 3. Oros pre-registrados

Nuevo `tests/test_hf_luf.cpp` (puro):

| Caso | Oro |
|---|---|
| Absorción D en 1/4 y 3/4 | medias distintas de la del punto de reflexión; se reportan las tres |
| Sin flare | LUF idéntica a la actual (0 duplicación de SID) |
| Con flare `F=1e-5` | LUF sube **4–5 MHz** respecto a calma, una sola vez |
| D‑RAP vs NOAA | fórmula documentada con `cos^0,75χ`; se cita la fuente leída |
| `HfP533` conectado | `git grep` muestra uso en producción, no sólo test |
| Regresión | `ctest` sin regresión sobre la base de **75** tests |

## 4. Puerta visual, coste y alcance

- S9 cambia números del circuito HF → re-disparar DW.48 para el
  **circuito HF** con UI oculta, 18 campos, pares estrictos, contraste
  3×3, manifiesto SHA256 y veredicto por slice; LUF antes que MUF.
  Si no es medible → **NO VERIFICADA**; no se reutiliza PASS de V6.
  Log y PNG conservados con ruta citada.
- 0 draws nuevos; `DRAW_GATE` no aplicable; frame NO MEDIBLE; sin PASS
  de coste ni de frame. Sin Android; sin merge antes del veredicto.

@IMPLEMENTADOR

## v2 — reservas fijadas ANTES de medir

Veredicto: CONFORME con reservas, GO no concedido.

1. **Fixture del oro de flare (decisivo)**: `muf=10 MHz`, `foF2=8 MHz`,
   `lat=40°`, `lon=60°`, `utc=2026-06-01T12:00Z` → `lst=16 h`,
   `dayF=0,5`; `F_calm=1e-8` y `F_flare=1e-5` W/m². Se reportan LUF en
   calma y con flare con el mismo fixture; delta esperado **4–5 MHz**
   (con `flareAbsorb=2,5·(F/1e-6)^0,75·(0,3+0,7·dayF)` da ~4,57).
2. **D‑RAP vs NOAA**: en ejecución se leerá la documentación NOAA
   D‑RAP y se citará la URL exacta y la fórmula
   `HAF ≈ (10·log10 Fx + 65)·cos^0,75χ MHz`. `deriveLUF` sigue siendo
   la **única** fuente del SID; `dRapLuf` **no vuelve a aplicar**
   `sqrt(1+F/1e-6)` cuando el SID ya entró.
3. **`HfP533` conectado**: se usarán `secantMuf` y `foEsFbEs` en el
   circuito, con `git grep hfp533::` mostrando uso en producción, no
   sólo en el test. Se reporta el impacto en MUF y LUF antes/después.
4. **Absorción 1/4 y 3/4**: geometría de salto declarada (punto de
   reflexión en 1/2; entrada y salida de capa D en 1/4 y 3/4 del
   camino), con `cosχ` calculado en esos puntos. Se reportan las tres
   medias (1/4, 1/2, 3/4) sin cherry-picking y sin duplicar el flare.
5. **Etiqueta F1**: `App.cpp:2842` (`0,8·hmF2`) y el tooltip en
   `App.cpp:5607`, además del README, pasarán a decir **estimación
   `0,8·hmF2`, no medida**; se citarán las líneas exactas en el acta.
6. **Puerta visual**: circuito HF con UI oculta, 18 campos, pares
   estrictos, contraste 3×3, manifiesto SHA256, veredicto por slice,
   **LUF antes que MUF**; log y PNG conservados con ruta citada; si no
   es medible → NO VERIFICADA, sin reutilizar V6.
7. **Coste**: 0 draws; `DRAW_GATE` no aplicable; frame NO MEDIBLE; sin
   PASS; `ctest` de 75 a **76** sin regresión.

@IMPLEMENTADOR
