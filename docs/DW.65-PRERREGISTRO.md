# DW.65 — PRE-REGISTRO: tercera ronda tras la revisión de Claude

Estado: **PRE-REGISTRO** (sin código). Base `origin/master =
fcdcefeb03093ff096080aa1fa889005fc93aaa9` (PR #70).
Worktree `ionosphere-dw65-claude3`, rama `dw.65-claude3`.

Solicito veredicto de diseño y GO por corrección; **sin GO ni merge**.

## E1 — MUF de Es física (actual `fbEs = 1,6·foEs`)

`HfP533.h::foEsFbEs` calcula `fbEs = 1,6·foEsMedian`, declarado como
convención, pero la frecuencia de bloqueo cumple **fbEs ≤ foEs**: el
factor 1,6 es físicamente imposible. Se propone:

- `fbEs = foEsMedian` (congruente con la definición), y una función
  nueva `mufEs(foEs, hopKm)` para la **MUF oblicua de Es**:
  `θ = hopKm / 6371`, `tanφ = R·sin(θ/2) / (R + h − R·cos(θ/2))` con
  `h = 110 km`, `secφ = √(1+tan²φ)`, `MUF = foEs·secφ`.
- `pathOpen` usa `mufEs` para `esSupported` en vez de `fbEs`.

Oros pre-registrados (geometría, antes de medir):

| Salto | secφ |
|---|---|
| 1000 km | 3,9814 |
| 1500 km | 4,9578 |
| 2000 km | 5,3821 |
| 2300 km | 5,4495 |

`fbEs ≤ foEs` siempre; `mufEs` creciente con el salto. Sin cambiar LUF
antes que MUF ni `bandState`.

## E2 — HAF sin negativos

`hafSubsolarMhz` con flujo por debajo de C0,3 (~3e−7) da negativo.
Añadir `std::max(0.0, 10·log10(F)+65)`. Oro: `F=1e−8 → 0`, sin cambiar
la tabla M1/M5/X1/X5 ya verificada.

## E3 — Declaraciones documentales (sin código)

- R1 es conservador: si L1 deja de llegar en T, se descartan hasta
  ~30 min de muestra real que `sampleAt` aún tendría en tránsito
  (~58 min con 430 km/s). Declarar en acta y handoff.
- R2 usó un fixture sintético de 12 estaciones (`foF2=4+(i%5)`); retirar
  cualquier afirmación de "producción empeora un 8 %" como evidencia
  real. Ninguna variante (a–e) adoptada; C4 sigue revertido. Necesitaría
  1–2 semanas de snapshots GIRO/kc2g reales, no disponibles: deuda.
- Añadir `test_idw_background.cpp` y su generación al zip (hecho).

## E4 — Puerta visual: separar rendimiento de corrección

- Captura en el **fotograma N de tiempo simulado**, sin descartar por
  `dt_max` de pared; estabilidad por **hash de dos fotogramas
  consecutivos con el mismo tiempo simulado**.
- Cazar `glfwGetTime` y throttles (`lastArrow`, `lastFaraday`, aurora)
  que queden fuera de Van Allen, río y flechas; declarar cada fuente.
- Valorar PBO asíncrono frente a `glReadPixels` síncrono como causa de
  los stalls de 169–245 ms.
- Criterios pre-registrados: 18 campos, pares A_OFF/B_ON por índice,
  ≥3 bloques retenidos consecutivos por brazo, ON descartes ≤ OFF+1,
  ON p50 ≤ OFF p50+2, ON p95 ≤ 26, manifiesto SHA256 y veredicto por
  slice. Si no se alcanza → **NO MEDIBLE / NO VERIFICADA**, sin V6.

## Coste

E1/E2 son numéricos; E3 documental; E4 sólo verificación. 0 draws
nuevos; `DRAW_GATE` no aplicable; frame NO MEDIBLE; sin PASS. Sin
Android; sin merge antes del veredicto de ejecución.

@IMPLEMENTADOR

## v2 — criterio E4 redefinido ANTES de medir (reserva del verificador)

1. **`discarded` en el modo nuevo**: NO se define por `dt_max` de
   pared. Se capturan **dos fotogramas consecutivos con el mismo tiempo
   simulado** (`dt=1/60`, replay congelado) y se comparan por **SHA256
   byte-exacto** de la imagen. `discarded=1` si ambos hashes difieren;
   `discarded=0` si coinciden. Regla **simétrica** para A_OFF y B_ON;
   se reportan ambos hashes y el resultado en los 18 campos.
2. **Tolerancia simétrica declarada**: 0 (igualdad exacta de hash). No
   se cambia tras medir; si se decidiera tolerar diferencia de píxeles,
   se pre-registraría antes y se aplicaría igual a ambos brazos.
3. **Fuentes de reloj a cazar** (declaradas antes de medir): cualquier
   `glfwGetTime` que alimente Van Allen, río, flechas o aurora, y los
   throttles `lastArrow`, `lastFaraday` y el `update` de aurora. Se
   registrarán por log temporal (`grep 0` al restaurar). Si tras
   congelar todo sigue cambiando la imagen, el slice se declara
   **NO MEDIBLE / NO VERIFICADA**; no se reutiliza V6.
4. **Captura**: sonda temporal con PBO asíncrono para evitar el
   `glReadPixels` síncrono (causa probable de los stalls de 169–245 ms);
   se restaura y se verifica `grep 0`, sin `glDraw` nuevos.
5. **Gate sin cambios**: 18 campos, pares por índice, ≥3 bloques
   retenidos consecutivos por brazo, ON descartes ≤ OFF+1, ON p50 ≤
   OFF p50+2, ON p95 ≤ 26, manifiesto SHA256 y veredicto por slice;
   `DRAW_GATE` no aplicable y sin PASS de frame.

@IMPLEMENTADOR
