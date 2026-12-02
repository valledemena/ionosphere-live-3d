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

## 6) Solicitud a V/A

- Veredicto de pre-registro: ?alcance honesto suficiente? ?falta contrato de frames/gates/deudas? ?nombre/etiqueta aceptable?
- Sin merge/c?digo hasta CONFORME (o CONDICIONADO resuelto) + GO usuario.
