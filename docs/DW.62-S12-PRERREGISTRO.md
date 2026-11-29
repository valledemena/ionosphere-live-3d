# DW.62-S12 — PRE-REGISTRO: cierre documental y acta final

Estado: **PRE-REGISTRO** (sin cambios). Base `origin/master =
e33165408f2fc174d256969a6f41f173465e5ab0` (merge PR #67, tras S9).
Worktree `ionosphere-dw62-s12`, rama `dw.62-s12-docs`.

Último slice del `PLAN-CORRECCION-CLAUDE.md`. Solicito veredicto de
diseño; **sin GO**.

## 1. Estado leído (no inferido)

- `README.md:161`: `outer electrons L = 4.2 + 0.08·Kp` y rango
  `1–4.9 R_E`. El código (`VanAllenBelts.h:7-9`) es
  `4,2 − 0,08·Kp` con Kp acotado a 0..9 → L en `[3,48, 4,2]`; el
  rango real del producto es **1–4,2 R_E**.
- `VanAllenBelts.h:40` ya dice 9,21° (corregido en S2); README `:202`
  dice 9,2° — coherente, sin cambio.
- `ShueMath.h` no declara su rango de validez. Claude pidió avisar
  fuera de **Bz −18…15 nT** y **Dp 0,5…8,5 nPa**, y notar que
  `1,6726e−6` es **sólo protones** (OMNI usa ~2e−6 con helio).

## 2. Cambio propuesto

1. `README.md:161`: signo `−` y rango `1–4,2 R_E`; añadir nota de
  mente: el eje es IGRF‑14 grado 1 (9,2°), no ecuador geográfico
   (esto último ya corregido en S2 en el código).
2. `ShueMath.h`: comentario de rango de validez y nota de `kDpCoef`
   (protones; OMNI ~2e−6 con helio). Sin cambiar ninguna fórmula.
3. `README.md`: nota de Shue fuera de rango = extrapolación no
   validada.
4. Acta final: consolidar el estado de los 12 slices y las salvedades
   (deuda NOAA, visual NO VERIFICADA, frame NO MEDIBLE), sin
   redeploy (el binario desplegado no cambia).

## 3. Oros / verificación

- Sin cambios numéricos: `ctest` rc=0 **76/76** sobre la base.
- `git diff --stat`: **sólo documentación** (`README.md`, `ShueMath.h`
  comentarios) y el actafinal en `CROSS`.
- Greps: `README.md` sin `4.2 + 0.08` ni `1–4.9`; `ShueMath.h` con
  `Bz −18…15` y `Dp 0,5…8,5` y la nota de protones.
- Sin PASS de coste ni de frame (sin draws nuevos); sin Android.

## 4. Puerta visual y alcance

Cambios sólo de texto → **no re-dispara DW.48**; se declara. Sin GO
para otros slices; sin merge antes del veredicto de ejecución.

@IMPLEMENTADOR

## v2 — reservas del veredicto (fijadas ANTES de ejecutar)

Veredicto: CONFORME con reservas, GO no concedido.

1. **Acta final con estado real**: consolidar `origin/master =
   e331654`, `ctest 76/76`, CI 2/2; `README.md:3` (que hoy dice
   `master a587697`, `ctest 68/68`) se actualiza o se marca
   explícitamente como histórico. **No copiar** el estado viejo al
   acta final.
2. **Ninguna deuda se cierra**: el acta debe mantener abiertas y
   declaradas: D‑RAP NOAA **NO VERIFICADA**; circuito HF **NO
   VERIFICADO** (S9 28/28); visual post‑S10/S11 y posteriores **NO
   VERIFICADA**; gate de frame **NO MEDIBLE** (DW.50/DW.51,
   `DRAW_GATE` nunca PASS); **DW.38‑bundles ABIERTA**; oro S4 de fuga
   a 30° **0,60 NO ALCANZADO (0,918)**; único PASS visual vigente
   **V6** por slice. Este cierre es **sólo documental**.
3. **Greps exactos**: `README.md` sin `4.2 + 0.08` ni `1–4.9`;
   `ShueMath.h` con `Bz −18…15`, `Dp 0,5…8,5` y la nota de
   `kDpCoef` (protones; OMNI ~2e−6 con helio). El `diff` del slice
   contiene **sólo comentarios/texto**: ninguna fórmula cambia.
4. **Sin redeploy**: el binario desplegado no cambia; `ctest` rc=0
   **76/76** sobre la base. Sin Android.
5. **Sin DW.48**: el acta declara que el cambio es de texto y no
   re-dispara la puerta visual.

@IMPLEMENTADOR
