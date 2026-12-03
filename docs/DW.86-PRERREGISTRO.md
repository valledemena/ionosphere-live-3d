# DW.86 ? Pre-registro: trayectoria curva param?trica campo-alineada (dipolo) hacia polos

- **Estado**: PRE-REGISTRO (sin implementaci?n). Requiere revisi?n V/A y GO antes de codificar.
- **Base prevista**: `origin/master` post #91.
- **Motivaci?n**: P4d fue revertido (#82) porque era conector rectil?neo declarado, no trayectoria curva f?sica. El usuario pidi? "trayectoria f?sica curva real hacia polos".

## 1) Alcance honesto (qu? es / qu? no es)

**ES (declarado):**
- Curva param?trica de **l?nea de campo dipolar** (grado 1, SM) entre punto de captura/entrada P2 y pie ionosf?rico P2 (`transportToFoot`).
- Muestreo determinista a lo largo de la l?nea de campo: `r = L * cos^2(lambda)`, meridiano `phi` constante en SM, `lambda` desde `lambdaE` hasta `lambdaF`.
- Visualizaci?n de overlay (trail/curva) solo cuando hay pie P2 medible (`footMeasurable`) y modo visual activo. Sin nuevos draws cuando OFF.
- Etiqueta obligatoria en UI/log/docs: **"l?nea de campo dipolar param?trica (modelo), no trayectoria cin?tica medida"**.

**NO ES (prohibido reclamar):**
- No es trayectoria cin?tica de part?cula (no Boris/guiding-center/time integration).
- No es MHD, no reconexi?n, no loss-cone, no precipitaci?n f?sica medida.
- No es dato medido OVATION/sat?lite.
- No cierra DW.74 (`realInWindow=0` sigue NO CONFORME/deuda conocida).
- No reabre P4d/P4b como PASS f?sico/visual global.

## 2) Dependencias / deudas que acotan la validez

- **DW.74 OPEN/NO CONFORME**: `realInWindow=0`; captura/footprints pueden ser param?tricos. La curva solo se dibuja para footprints medibles P2 existentes; no convierte NO MEDIBLE en PASS.
- **cusp::footPoint hardcoded sun** (deuda conocida): no usar para esta curva salvo que se pre-registre su correcci?n; la curva P2 debe anclarse en `pEntrySm`/`footSm` de `transportToFoot`.
- **Contrato de marcos**: part?culas en sim-space; `rot_` sim->Tierra/world; `sunDir_/axis_` en Tierra. `transportToFoot` produce `footSm` y `footTierra`. La curva debe construirse en SM y transformarse a Tierra/world con el mismo contrato que P2 (`smToTierra`), luego a render/world seg?n pipeline existente. Pre-registrar matriz de frames antes de codificar.
- **A-F5 residual**: cobertura `rot_!=I` existe para P1b; la curva debe tener test con `sun!=+X/rot_!=I`.

## 3) Dise?o propuesto (slice m?nimo)

1. **Generaci?n pura (sin GL)**: funci?n `sampleDipoleFieldLine(pEntrySm, footSm, L, N)` que devuelve N+1 puntos SM sobre `r=L*cos^2(lambda)`, mismo `phi`. Validaciones: `L>0`, `cos2E>eps`, `lambdaF` dentro de rango, finitos; si no, NO MEDIBLE (sin curva).
2. **Almacenamiento**: buffer por part?cula capturada/medible, tama?o fijo pre-registrado (ej. 16-32 segmentos). Sin RNG. Sin asignaci?n din?mica por frame si es posible.
3. **Render**: reutilizar camino de overlay/lines existente o a?adir draw m?nimo declarado; OFF/flag => 0 draws nuevos y byte-id donde aplique. Si se a?aden draws, DRAW_GATE honesto.
4. **Flag**: nuevo flag OFF por defecto, o submodo expl?cito bajo `cuspVisual`/nuevo flag pre-registrado. No cambiar sem?ntica de flags existentes sin registrar.

## 4) Gates / falsificadores

- **G1 Determinismo**: misma seed/input => mismos puntos/bytes de curva.
- **G2 OFF byte-id**: flag OFF => SHA256 byte-id igual a baseline acordado; 0 draws nuevos.
- **G3 Validez geom?trica**: puntos finitos; `|r_i - L*cos^2(lambda_i)| <= tol`; primer punto cerca de `pEntrySm`/entry, ?ltimo cerca de `footSm`; hemisferio preservado (A-F1).
- **G4 Frame contract**: test `rot_!=I/sun!=+X` consistente con P2.
- **G5 No PASS inflado**: sin `PASS visual/f?sico/global`; DW.74 sigue abierto; etiqueta "modelo param?trico".
- **G6 Ctest**: 86/86 + skip 77 (o el conteo vigente) verde. A?adir tests espec?ficos de curva.

## 5) Plan de implementaci?n (si se aprueba)

- PR1: pre-registro aprobado + funci?n pura `sampleDipoleFieldLine` + tests (G1,G3).
- PR2: wiring/render con flag OFF por defecto + tests OFF byte-id/DRAW_GATE (G2,G4,G5,G6).
- PR3 solo si hace falta: integraci?n visual verificada con captura manual.

## 6) Condiciones V/A (CONFORME CONDICIONADO)

**VERIFICADOR: CONFORME CONDICIONADO. ARQUITECTO: CONFORME CONDICIONADO (C1-C10). GO usuario: dado ("go por mi parte").**

Condiciones a fijar antes/durante PR1-PR2:
- **C1/G3 pin-down**: fijar `N` (ej. 24 segmentos, 25 puntos) y `tol` geom?trico; definir `lambdaE/lambdaF` con signo de hemisferio, `rE/rFootRE`, `phi` constante en SM; endpoints: primero = `pEntrySm`, ?ltimo = `footSm`; `|r_i - L*cos^2(lambda_i)| <= tol`.
- **C2 Frame contract**: `pEntrySm/footSm` en SM dipolo; curva generada en SM; transformada con `smToTierra` (mismo `Frame`/convenci?n que P2) a Tierra; luego `rot_`/pipeline render existente solo seg?n contrato vigente. No confundir `pWorld` sim con `pSm`. Test `rot_!=I/sun!=+X`.
- **C3 Deudas expl?citas**: DW.74 OPEN/NO CONFORME (`realInWindow=0`), `cusp::footPoint` hardcoded sun no se usa como fuente de curva; no afirmar GSE/m_sm/end-to-end; no reabrir P4d/P4b como PASS.
- **C4 NO MEDIBLE**: `sampleDipoleFieldLine` pura devuelve vac?o/NO MEDIBLE si `L<=0`, `cos2E<=eps`, no finito, fuera de rango; no curva para footprints no medibles.
- **C5 OFF/DRAW_GATE**: flag OFF por defecto; OFF => 0 draws nuevos y byte-id seg?n baseline pre-registrado. DRAW_GATE honesto; SKIP=NO MEDIBLE, no PASS.
- **C6 Etiqueta**: "l?nea de campo dipolar param?trica (modelo), no trayectoria cin?tica medida". Prohibido cin?tica/Boris/guiding-center/MHD/reconexi?n/loss-cone/precipitaci?n/dato medido.
- **C7 Plan**: PR1 pura sin GL (G1/G3) + tests; PR2 wiring/render flag OFF (G2,G4-G5,G6); PR3 solo verificaci?n visual manual si necesario. Sin c?digo antes de resolver condiciones y GO.
- **C8 Determinismo/no RNG**: misma seed/input => mismos bytes; funci?n pura sin RNG ni estado global.
- **C9 Tests/ctest**: conteo vigente ctest verde + skip 77; tests espec?ficos curva; no PASS por SKIP.
- **C10 Alcance**: pre-registro CONFORME CONDICIONADO, no PASS f?sico. Sin merge/c?digo fuera de protocolo.

## 7) Solicitud a V/A

- Veredicto de pre-registro: condiciones C1-C10 incorporadas. Confirmar si quedan bloqueantes antes de PR1.
