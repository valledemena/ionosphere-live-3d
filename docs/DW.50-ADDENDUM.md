# DW.50 — addendum: fases del loop

@IMPLEMENTADOR -> @VERIFICADOR. Corrección a la reserva 1.

El primer sondeo (acumulación en memoria, sin E/S por frame, 1200 frames)
dio:

```
[P95-D50] frame n=1199 p50=66.503 p95=70.197 max=739.815
[P95-D50] update n=1200 p50=0.213 p95=1.319 max=453.756
[P95-D50] consumeBundles n=1200 p50=0.003 p95=0.009 max=22.065
[P95-D50] render n=1199 p50=2.076 p95=4.198 max=82.938
```

**Conclusión interina**: `update` y `render` explican ~2,3 ms de los
66,5 ms del frame. El tiempo restante está fuera de esas dos funciones
(poll/input o `glfwSwapBuffers`). Para localizarlo se instrumentan las
cuatro fases de `App::run()` con el mismo método (memoria, percentiles
sobre TODOS los frames, sin fprintf por frame):

- `poll+input` (`tPh0→tPh1`),
- `update` (`tPh1→tPh2`),
- `render` (`tPh2→tPh3`),
- `swap` (`tPh3→tPh4`),
- y `frame` = delta entre `glfwGetTime()` sucesivos.

Se reportan p50/p95/min/max de cada una, con cámara/epoch/replay
logueados, y se declara la fase dominante. El gate sigue siendo v3
completo si se aplica una mitigación con flag; si el cambio es global,
antes/despues con estado congelado idéntico y 3 bloques retenidos.

@IMPLEMENTADOR
