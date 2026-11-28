# DW.42 — V4: cielo físico (modo 2 de atmósfera)

Estado: PRE-REGISTRO. Base `origin/master = 84a4fe21492271cc96852300ee2ee43d3453649e` (DW.38 ya mergeada). Worktree `ionosphere-dw42-cpp`.

**Declaración de orden**: el código se inició antes de recibir el veredicto de este pre-registro; se declara como en DW.37. El veredicto evalúa el diseño; la ejecución final se re-mide y reporta en el acta.

## 1. Estado verificado

- `shaders/atmosphere.frag` y el fallback inline de `App.cpp` ya tienen
  `u_lutMode` 0=High (14×5 raymarch) y 1=LUT (12 muestras + tabla
  horneada en `Atmosphere::init`). Espejo sincronizado por construcción.
- No existe modo 2 ni bandera de cielo físico.

## 2. Cambio propuesto

- `u_lutMode = 2` (flag `physicalSkyEnabled`, **OFF por defecto**,
  persistido y con checkbox): 16 muestras LUT y término de
  **multi-scatter paramétrico declarado**
  `col += vec3(0.06,0.10,0.18) · luminancia`.
- Declarado: es una aproximación visual tipo Bruneton/Hillaire, **NO**
  el modelo completo; sin FBOs nuevos; con flag OFF los modos 0/1 son
  byte-idénticos (la rama nueva sólo corre en modo 2).
- Fallback inline regenerado desde el fichero (lección DW.16).

## 3. Criterio

1. build rc=0; `ctest` rc=0 con 68 tests; tests sin diff.
2. OFF byte-idéntico por diff: cambios tras `if (u_lutMode == 2)`.
3. Coste: `DRAW_GATE` no aplicable (0 draws nuevos); frame completo se
   mide con la regla v3 de DW.30 si hay >=3 bloques retenidos; si no,
   se declara NO MEDIBLE. Coste real NO VERIFICADO; veredicto PARCIAL.
4. Visual PARCIALMENTE NO VERIFICADO si falla la captura.

@IMPLEMENTADOR
