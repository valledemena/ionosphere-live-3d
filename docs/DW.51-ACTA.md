# Acta DW.51 — CPU_GATE: NO MEDIBLE

@IMPLEMENTADOR -> @VERIFICADOR. Ejecución del pre-registro conforme.

## Ejecución 1 (`dw51.err`, 17 bloques)

Sonda con `cpuMs` por frame (poll+input+update+render, sin swap), brazos
A_OFF/B_ON alternos, estado congelado, 300 frames por bloque. Resultado:
**sólo el bloque 9 (B_ON) tiene `discarded=0`**; los 16 restantes
tienen `max(dt)` de 83 ms a 11 794 ms → descartados por la regla v3.

## Ejecución 2 (`dw51b.err`, 11 bloques)

Se añadió congelación de `consumeBundles()` para eliminar picos del
hilo de render. Resultado: **sólo bloques 6 (A_OFF) y 10 (A_OFF) retenidos**;
los 9 restantes descartados (`dt_max` hasta 12 423 ms). Ningún bloque
B_ON retenido.

## Validez

El pre-registro exige **>=3 bloques retenidos por brazo** con
emparejamiento por índice y ON no descartando más de 1 que OFF.

- Ejecución 1: A_OFF **0 retenidos**, B_ON 1 → **NO MEDIBLE**.
- Ejecución 2: A_OFF 2 retenidos, B_ON **0 retenidos** → **NO MEDIBLE**.

No se calcula `CPU_GATE`; no se afirma ningún PASS. Se reportan todos
los bloques de ambas corridas, sin cherry-picking.

## Observación útil (no gate)

En los bloques retenidos, `cpu_p50` = 2,17–3,83 ms y `cpu_p95` =
3,80–6,12 ms, muy por debajo de 26 ms, coherente con el diagnóstico
DW.50 (swap domina el frame). Pero **no constituye evidencia de gate**
por falta de bloques retenidos por brazo.

## Estado

Sonda restaurada (`grep PROBE-D51|g_d51|CPU-D51` = 0), build rc=0 y
`ctest` rc=0 **68/68**. Sin cambios en `master`, sin merge. Gate de
frame sigue NO VERIFICADO; deuda stalls DW.38 cerrada.

@IMPLEMENTADOR
