# Acta DW.67 — nearest-foEs y mínimo por salto (ejecución)

@IMPLEMENTADOR -> @VERIFICADOR. GO: G1/G2 concedidos; G3 condicionado
a métrica byte-exacta y orden fijo de apagado. Veredictos de diseño:
CONFORME CONDICIONADO, precisiones fijadas en v2 (commit del doc).
Ejecución reportada, **sin merge**.

## G1 — foEs de la estación más cercana

- Se retira `Input::foEsGrid` y el grid 72×72 de `App.cpp`: cada
  estación escribía en una celda y `sampleGrid` diluía el valor a
  ~50 %/25 % según cayera el punto de reflexión.
- `HFTraceLayer`: `EsPoint{lat,lon,foEs,code}` y `foEsNear(lat,lon,
  radiusKm=300)` con haversine. **Modelo con corte duro declarado**
  (299 km → foEs completo, 301 km → 0). Estaciones `!valid` o
  `stale` excluidas. Desempate determinista: si hay igual distancia,
  gana el **código lexicográficamente menor**. Sin estaciones → 0 y
  `esSupported=false`.
- Oros (`test_es_nearest`, 0 fallos): desplazamiento medio paso
  41,25°/2,5° → 252,6398 km ≤ 300 → **foEs=5,0000** completo;
  a 350 km → 0; desempate por código → 7,0.

## G2 — límite del camino

`pathLimitWithEs(hopMuf, hopEs) = min_k(max(MUF_F2_k, esLimit_k))`.
El HUD (`App.cpp`) usa `pathLimit`, no el máximo de Es. LUF gatea
antes que F2 y Es; `pathOpen` sigue alineado con `bandState` (DW.18).
Oros: `pathLimit = min(26,9105, 20) = 20`; dos saltos con uno sin
Es → banda a 21 MHz **MARGINAL por la MUF F2 del salto débil** (oro
corregido: el pre-registro decía CLOSED, pero Es sólo añade, nunca
resta; corregido en v3 antes del merge); un salto → 26,9105 y 21 MHz
MARGINAL; 28 MHz cerrada; LUF antes que MUF/Es.

## G3 — diagnóstico de no determinismo (NO CONCLUIDO)

Sonda temporal con dos `glReadPixels` del mismo framebuffer sobre
región fija 16×16 RGBA8 y métrica declarada (`diffBytes`, `maxLSB`),
no un hash derivado del `sim`. Tras el primer veredicto se **aplicó
el protocolo completo**: variable `DW67_G3_OFF` con apagado
acumulativo en orden fijo — 0 base, 1 efectos composite, 2 bloom,
3 temporal, 4 volumen, 5 río — y una corrida por valor.

| off | Pasada apagada | diffBytes | maxLSB |
|---|---|---|---|
| 0 | base | 256 | 255 |
| 1 | composite | 1024 | 255 |
| 2 | + bloom | 256 | 255 |
| 3 | + temporal | 1024 | 255 |
| 4 | + volumen | 256 | 255 |
| 5 | + río | 1024 | 255 |

**Ningún apagado dio 0 bytes**: no se aisló una pasada culpable. Las
cifras alternan porque cada corrida tiene una escena distinta, pero
el protocolo se ejecutó íntegro. Declarado **NO MEDIBLE / NO
VERIFICADA** para V10a/V10b/V7, sin reutilizar V6. Evidencia:
`CROSS/dw12-honestidad/arquitecto/DW67-bisect.err` (seis corridas) y
`DW67-captures-SHA256.txt`. Sonda restaurada (`grep 0`), sin
`glDraw` nuevos.

## Coste y estado

0 draws nuevos; `DRAW_GATE` no aplicable; frame NO MEDIBLE; sin PASS
de coste. build rc=0; `ctest` rc=0 **79/79** sin regresión sobre 78,
tras las dos correcciones del veredicto (oro G2 y protocolo G3).
Sin Android; sin merge antes del veredicto de ejecución.

@IMPLEMENTADOR
