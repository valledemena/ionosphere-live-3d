# DW.74-P1c — ACTA DE EJECUCION: NO CONFORME

**Estado: NO CONFORME. Sin merge. PR#80 abierto, head `906cf11`, base `4ca406bc`.**
Veredictos: @ARQUITECTO NO CONFORME + @VERIFICADOR NO CONFORME (criterio
pre-registrado `N_cap DESPUES ∈ [3,13]` fallido, `N_cap=0`).

## 1. Criterio pre-registrado (ANTES de medir)

`docs/DW.74-P1c-PRERREGISTRO.md`: CONFORME sii `N_cap DESPUES ∈ [3,13]` y `>=1`;
si `N_cap=0` -> **NO CONFORME, no merge, no reabrir P1, no arreglar, no post-hoc**.
El resultado cae exactamente en el caso NO CONFORME previsto.

## 2. Evidencia (CI real run 46728595536, head 906cf11)

| | tested | inWindow | N_cap |
|---|---|---|---|
| ANTES (pie declarado) | 371 | 371 (declarado) | 8 |
| DESPUES (particula real) | 373 | 0 (real) / 373 (declarado) | 0 |

- `N_cap DESPUES=0` -> fuera de `[3,13]` -> **FAIL** (aceptacion pre-registrada).
- `N_cap>=1` FAIL; control positivo `N_cap>=1` FAIL.
- Baseline `N_cap ANTES ∈ [3,13]` OK; `tested>=captured` OK;
  `inWindow<=tested` OK; repetibilidad bit a bit OK; OFF byte-id `0/0/0` OK;
  controles +/- OK.
- CI: `97% tests passed, 3 tests failed out of 87`:
  `p1_capture`, `cusp_capture`, `p1_inwindow`.
  **Son fallos de ACEPTACION, no regresiones unitarias** (ningun otro test fallo).
- No se oculta el CI rojo; no se renombra como regresion; no se ajusta la banda
  ni los oros post-hoc.

## 3. Hallazgo (MEDIDO)

La captura P1 (`N_cap=8`) **no deriva de la posicion real de las particulas**:
0 de 373 particulas testadas caen en la ventana declarada. La captura P1 es una
**eleccion parametrica declarada** sobre `cusp::footPoint(Λ_c, MLT=12)`, no una
consecuencia de la cinematica de la particula (`p_entry`). DW.73-P1b ya lo
anticipaba (`inWindowCount=0`). P1 NO se reabre ni se "arregla".

## 4. Correcciones a la evidencia (observaciones del verificador)

### 4.1 RNG — afirmacion "sin cambios" era FALSA
- El pre-reg decia "RNG sin cambios (mismo seed/orden)". **Correccion:** con el
  pie declarado, `inWindow(foot)` siempre es true, por lo que `rng_.next()` se
  llama **para cada particula testeada**. Con inWindow real, `captureWindow=0`,
  por lo que `rng_.next()` **no se llama** y el orden del RNG (incluido el
  respawn) cambia.
- No hay **RNG extra** (sigue Mulberry32 `kSeed=0x5EED1963`, `kFcap=0.02`),
  pero **la secuencia de llamadas cambia** -> no hay byte-id P1. Se registra
  aqui; no se oculta.

### 4.2 Default del flag
- `capturePerParticle_=true` es el **default** del branch. Eso rompe P1/P1b
  (`cusp_capture`, `p1_inwindow` fallan) si se mergease. El modo `false`
  (baseline) NO es default, y los tests no lo invocan explicitamente.
- Como el slice es NO CONFORME y **no se mergea**, este default no afecta a
  `master`. Se documenta para que no se reutilice el branch como si fuera
  neutro.

## 5. Lo que NO se afirma

- No PASS global/visual/fisico. No dato medido, no fisica nueva.
- No se reabre P1/P2/P3/P4/P5. No se reutiliza V6.
- El hallazgo NO cierra la deuda como fisica: solo documenta que la captura es
  un modelo parametrico declarado.

## 6. Estado

- PR#80 OPEN, sin merge, sinGO del usuario para merge.
- Codigo y evidencia conservados (head 906cf11); este acta es solo documento
  (no cambia el codigo sobre el que se emitio el veredicto).
- Opciones abiertas para el usuario: (a) cerrar la deuda como "modelo parametrico
  declarado"; (b) nuevo slice con otro enfoque (pie mapeado campo-alineado de P2)
  con pre-registro propio y medicion antes/despues de N_cap.

## 7. CIERRE DE LA DEUDA (2026-12-02)

- Decision del usuario: **(a) cerrar como modelo parametrico declarado**.
- La captura P1 (N_cap=8) se declara formalmente una **eleccion parametrica
  declarada** sobre el pie cuspideo `cusp::footPoint(Λ_c, MLT=12)`, NO una
  consecuencia de la posicion real de las particulas (`realInWindow=0`).
- P1 NO se reabre ni se modifica. No se mergea PR#80. No se abre un slice
  sustituto con pie P2 en este momento.
- Estado final: deuda documentada y CERRADA como hallazgo de honestidad,
  no como fisica verificada. Sin PASS. Sin merge.
