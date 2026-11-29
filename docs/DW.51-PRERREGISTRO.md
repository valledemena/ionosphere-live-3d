# DW.51 — CPU_GATE: métrica de coste de aplicación (pre-registro)

Estado: PRE-REGISTRO. Base `origin/master = a5876972bde949c88d47c8022f22306929189a65`. Rama `dw.51-cpu-gate`.

**Se escribe ANTES de cualquier medición de CPU_GATE.** No re-puntúa DW.50; su propuesta de métrica fue rechazada por tardía.

## 1. Métrica (pre-registrada)

Por frame, **una sola suma por frame**:

```
cpuMs(frame) = (tPh1-tPh0) + (tPh2-tPh1) + (tPh3-tPh2)
             = poll+input + update + render
```

`glfwSwapBuffers` se excluye (presentación/vsync, p50 64,023 ms en DW.50). **No** se suman p95 parciales.

## 2. Muestreo v3 (pre-registrado)

- Bloques de 300 frames; por bloque p50, p95, min, max de `cpuMs`; reportar TODOS.
- `DISCARDED` si `max(dt) > 100 ms` (dt de frame completo).
- Validez: >=3 bloques retenidos por brazo; ON no descarta más de 1 que OFF; emparejamiento por índice.
- Estado congelado: replayMode=true con replayEpoch fijo, cámara y UI fijas; log de epoch/cámara/Kp/viento/HF por bloque.

## 3. Brazos y gate (pre-registrados)

- A: `cinematicGrade=OFF`; B: `ON`; mismo binario, alternados por bloque.
- `CPU_GATE` (métrica NUEVA, **no sustituye** al gate de frame, que sigue NO VERIFICADO):
  1. `ON_p50 <= OFF_p50 + 2,0 ms`
  2. `ON_p95 <= 26 ms`
  sobre bloques retenidos.
- Si falla validez, corrida NO MEDIBLE y se repite; sin PASS por subset.

## 4. Salvedades

- Picos aislados de update/render en DW.50 obligarían a descartar bloques bajo v3; se reportan.
- Una distribución única de 1200 frames no es un gate.
- Sin PASS automático; veredicto del verificador; sonda restaurada `grep 0`, build/ctest rc=0 68/68; sin merge.

@IMPLEMENTADOR
