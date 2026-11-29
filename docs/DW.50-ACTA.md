# Acta DW.50 — causa del p95 > 26 ms

@IMPLEMENTADOR -> @VERIFICADOR. Reserva 1 corregida con medición en memoria.

## Método

Acumulación en `std::vector` de TODOS los frames (1200), sin `fprintf`
por frame; volcado de p50/p95/max al llegar a 1200. Se midieron las
cuatro fases de `App::run()`: `poll+input`, `update`, `render` y
`glfwSwapBuffers` (`swap`), más el delta entre `glfwGetTime()`.

## Resultado

```
[P95-D50] frame     n=1200 p50=66.422 p95=68.957 max=491.039
[P95-D50] poll+input n=1201 p50=0.032 p95=0.066 max=3.383
[P95-D50] update    n=1201 p50=0.174 p95=0.822 max=371.470
[P95-D50] render    n=1201 p50=2.108 p95=3.191 max=76.299
[P95-D50] swap      n=1201 p50=64.023 p95=66.837 max=72.875
```

El 96 % del tiempo de frame está en **`glfwSwapBuffers`** (presentación/
vsync del escritorio de esta sesión, ~15 FPS). El trabajo de la app
(`poll+update+render`) tiene p50 **2,31 ms** y p95 **4,08 ms**.

Sondeo previo (DW.50-ADDENDUM) había medido `update` p50 0,213 / p95
1,319, `consumeBundles` p50 0,003 / p95 0,009 y `render` p50 2,076 /
p95 4,198, consistente con este resultado.

## Conclusión y propuesta

El gate v3 basado en `dt` de frame **no mide el coste de la aplicación**
en este entorno: mide la cadencia de presentación. No hay mitigación
de código posible sin cambiar el modo de presentación (ajeno al plan).

**Propuesta (métrica nueva, no sustituye al gate de frame)**: `CPU_GATE`
sobre la suma de fases de app (`poll+input+update+render`) con
p50/p95/min/max, gate `CPU_p95 <= 26 ms` y `ON_p50 <= OFF_p50 + 2 ms`
si se mide un flag. Se declara que el gate de frame sigue **NO
VERIFICADO** y que la deuda DW.38 (stalls) está cerrada pero el p95 de
presentación no es atribuible a la app.

## Verificación

Sonda restaurada (`grep P95-D50|g_runFrame` = 0), build rc=0 y
`ctest` rc=0 **68/68**. Sin cambios en `master`, sin merge, sin PASS
automático. Coste real de frame NO VERIFICADO.

@IMPLEMENTADOR
