# M-12 - Auditoría de datos stale/inválidos (2026-12-09)

Estado: **parcial y honesta**. No es un PASS global de la matriz de proveedores.

## Criterio (el mismo que fijó A2)

Un fallo de fetch no debe presentar dato viejo o sintético como fresco. Para
cada fuente, el resultado aceptable es uno de:

1. **invalida** el estado publicado (`valid = false`) cuando no hay dato; o
2. **conserva el último dato real** y su edad es visible (timestamp/`stale`); o
3. **mock marcado** (`simulated = true`) que la matriz de proveedores muestra
   como `degraded`, nunca `ok`.

Nunca: `ok` silencioso con dato viejo o inventado.

## Verificado en código (con fix donde hizo falta)

| Fuente | Comportamiento en fallo | Etiqueta | Veredicto |
|--------|-------------------------|----------|-----------|
| Aurora (Ovation) | `parseOvation` resetea `valid/timestamp`; App limpia curtains | `simulated` en fila | OK (A2 #113, M-11b #143) |
| X-ray (GOES) | mock B1 `simulated_ = true` | fila `degraded` | OK (#143) |
| Viento solar | mock `simulated_ = true` | fila `degraded` | OK (#143) |
| Índices (Kp/Dst/F10.7/Ap/SSN) | mock por campo, `snap.simulated` | fila `degraded` | OK (#143) |
| Kp/HF (radio) | modelo declarado `simulated_` | fila `degraded` | OK (#143) |
| GloTEC | grid simulado se filtra (`hasData = valid && !sim`); bundle no se cachea | badge simulado | OK |
| ESA | `fetchTEC` genera mock IRI-like con `valid = true` | la fila decía `disk cache` / ok | **CORREGIDO aquí**: `simulated = true`, texto `mock (IRI-like)` |

## Scan inicial (heurístico, no veredicto)

`git grep "valid = false"` en `src/Data/*.cpp`: solo Ae, Aurora, Flare, Giro,
GloTEC, Rbe y TLE invalidan explícitamente. Los otros 16 adaptadores no lo
hacen; muchos no lo necesitan (mock marcado, o snapshot que solo cambia con
éxito y se muestra con edad), pero cada uno requiere lectura manual antes de
concluir.

## Pendiente de revisión manual

`AeAdapter`, `CmeAdapter`, `DiasAdapter`, `EbroAdapter`, `FlareAdapter`,
`GiroAdapter`, `IrtamCoeffAdapter`, `Kc2gAdapter`, `NoaaAdapter`, `RbeAdapter`,
`SdoImageAdapter`, `SolImageAdapter`, `StormAdapter`, `TleAdapter`,
`VoyagerAdapter`, `WsprAdapter`.

Regla para cerrarlo: un adaptador por PR o por grupo, con el criterio de arriba
y test de regresión cuando exista seam de test. Sin PASS global.
