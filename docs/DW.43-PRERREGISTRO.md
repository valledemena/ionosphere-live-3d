# DW.43 — V6: DOF aproximado en modo tour

Estado: PRE-REGISTRO. Base `origin/master = eef7e908b00cd4ca8f531de61c213b341e082da2`. Worktree `ionosphere-dw43-cpp`.

Declaración: el código se inició antes del veredicto (misma honestidad que DW.37/DW.42).

## 1. Restricción verificada y alcance

- El plan pide DOF/motion blur "solo en tour/heliosfera" y reconoce
  que **requiere depth texture**. `Framebuffer.h` sólo tiene
  `depthRenderbuffer`, no textura de profundidad.
- DW.22 descarta la historia al mover la cámara, así que el motion blur
  por reproyección tampoco es posible sin cambiar ese contrato.
- Por tanto se implementa un **desenfoque radial aproximado** (4 taps)
  en el composite, **sólo con `cineMode=true`**, flag `dofEnabled`
  **OFF por defecto** y persistido. Declarado: **NO es depth-of-field
  físico** y no hay motion blur; es una aproximación visual para el tour.
- Fallback inline regenerado desde `shaders/composite.frag` (DW.16);
  con flag OFF la salida es funcionalmente idéntica.

## 2. Criterio

1. build rc=0; `ctest` rc=0 con 68 tests; tests sin diff.
2. OFF byte-idéntico por diff (bloque detrás de `if (u_dofEnabled)`).
3. Coste: 0 draws nuevos → `DRAW_GATE` no aplicable. Se mide el frame
   con la regla v3 (p50 y p95) en modo tour; si p95 > 26 se declara
   **NO MEDIBLE / gate FALLA**, sin afirmar pase. Coste real NO
   VERIFICADO, veredicto PARCIAL.
4. Visual PARCIALMENTE NO VERIFICADO si falla la captura.

@IMPLEMENTADOR
