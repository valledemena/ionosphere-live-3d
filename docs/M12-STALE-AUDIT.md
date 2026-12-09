# M-12 - Auditoría de datos stale/inválidos (2026-12-09)

Estado: **auditoría de código completada**. No es un PASS global de la matriz
de proveedores ni una medida física.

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
| ESA | `fetchTEC` genera mock IRI-like con `valid = true` | la fila decía `disk cache` / ok | **CORREGIDO**: `simulated = true`, texto `mock (IRI-like)` (#144) |

## Revisión manual de los 16 adaptadores restantes (M-12b)

Leídos el fetch de alto nivel y el manejo de fallo de cada uno. Ninguno
presenta dato viejo o inventado como fresco:

| Adaptador | En fallo | Veredicto |
|-----------|----------|-----------|
| Ae | conserva último bueno; cache de disco solo si no había previo; edad declarada | OK |
| Cme | conserva último snapshot; `error_` | OK |
| Dias | conserva muestras; `error_` | OK |
| Ebro | conserva último dato; error o bloqueo 2 h declarado | OK |
| Flare | cache 24 h declarada + stale-while-revalidate + error con edad | OK (ejemplar) |
| Giro | conserva último dato bueno por estación (aceptación 5) | OK |
| IrtamCoeff | fail-soft: cache conservada, sin re-burst | OK |
| Kc2g | conserva último batch bueno; `error_` | OK |
| Noaa | stub offline permanente, sin fetch | n/a |
| Rbe | invalida/marca `valid` y error | OK |
| SdoImage | conserva imagen previa; `timeUtc` visible | OK |
| SolImage | conserva imagen; su hora real no se toca (la edad crece) | OK |
| Storm | conserva snapshot; `error_` | OK |
| Tle | stale-while-revalidate con gates; validez por grupo | OK |
| Voyager | stale-while-revalidate documentado; cache joven rotulada | OK |
| Wspr | snapshot intacto en fallo; éxito vacío es honesto | OK |

## Scan inicial (heurístico, no veredicto)

`git grep "valid = false"` en `src/Data/*.cpp`: solo Ae, Aurora, Flare, Giro,
GloTEC, Rbe y TLE invalidan explícitamente. Los demás no lo necesitan porque
conservan el último dato real con edad/error o sirven un mock marcado.

## Conclusión

- No se encontró otro bug de la clase A2 en los adaptadores: el patrón
  dominante es "conservar el último dato real con su edad/error" o "mock
  marcado" (criterios 2 y 3).
- El único defecto de etiquetado confirmado fue ESA (mock presentado como
  `disk cache`/ok), corregido en #144.
- Riesgo residual: el *consumidor* (App) podría dibujar un estado viejo sin
  etiquetar aunque el adaptador sea honesto. Se revisó para aurora (A2); las
  demás capas conservan el último grid válido y sus paneles muestran el
  timestamp. Se considera comportamiento declarado, no bug.
- Sin PASS global: auditoría de código, no una medida física.
