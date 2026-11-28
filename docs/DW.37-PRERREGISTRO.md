# DW.37 — F6: HF puntos de control P.533 + secante + D-RAP LUF + WSPR

Estado: PRE-REGISTRO (sin código de la feature). Base `origin/master` =
`c9b332b6fc4b667d0ba99ee2b5ee51b78f0f7069`. Worktree `ionosphere-dw37-cpp`,
rama `dw.40-hf-p533`.

Último slice del plan. Núcleo C++ puro, sin render ni red.

## 1. Estado verificado

- `Utils/HfMath.h`: secante con altura virtual, `hopGeometry`,
  `elevationForHop`, `m3000(hmF2)` y M(D) estilo P.1240 — **se reutiliza**,
  no se reimplementa.
- `RadioPropagationAdapter::deriveLUF(muf, foF2, lat, lon, utc, xrayFlux, kp)`:
  absorción D + término SID Sauer–Wilkinson simplificado — **se reutiliza**
  como LUF base.
- `HFTraceLayer.h:154-178`: `open` si `LUF <= f <= FOT`, `marginal` si
  `0.85·LUF <= f <= MUF`, LUF gatea antes que MUF (verificado DW.18).
- `StationSample` trae `foEs` y `hEs` de todas las estaciones.

## 2. Cambio propuesto

`src/Utils/HfP533.h` (header-only, puro):

1. `controlPoints(tx, rx, n)`: n puntos en gran círculo (declared), con
   distancia acumulada por punto.
2. `secantMuf(foF2, hopKm, hmF2)`: `foF2 · M(hmF2, hopKm)` usando
   `hfmath::m3000` y la ley M(D) existente. Secante = reutilizada.
3. `dRapLuf(lufBase, xrayFlux)`: corrección **declarada** tipo D-RAP
   `luf · sqrt(1 + F/1e-6)`, sobre el LUF base de `deriveLUF`. No se
   afirma que sea el algoritmo ITU-R oficial.
4. `foEsFbEs(samples)`: mediana de `foEs` sobre estaciones válidas;
   `fbEs = 1,6 · foEs` (convención declarada).
5. `pathOpen(freq, luf, muf, fbEs)`: `open` si `luf <= f <= muf`;
   additionally `esSupported` si `f <= fbEs`; se respeta el orden
   LUF→MUF verificado en DW.18. No inventa spots WSPR: valida una
   frecuencia dada contra el circuito.

## 3. Criterio binario

1. build rc=0; `ctest` rc=0 con **68 tests** (uno nuevo); tests
   existentes y `HfMath.h`/`RadioPropagationAdapter` sin diff.
2. Test determinista: gran círculo simétrico, secant MUF monótono con
   distancia, LUF crece con flujo X-ray, `fbEs` = 1,6·foEs, y
   `pathOpen` respeta LUF antes que MUF.
3. Coste CPU (`--bench`, 1000 repeticiones) reportado, **no sustituye**
   al gate de frame (NO MEDIBLE por DW.30, bug 90,8 MB abierto).
   0 draws, veredicto PARCIAL, visual NO APLICABLE.

## 4. No-goals

- No tocar `App.cpp`, `HfMath.h`, `RadioPropagationAdapter` ni HFTraceLayer.
- No red nueva, no merge sin veredicto.

@IMPLEMENTADOR
