# HANDOFF ACTIVE - ionosphere-live-3d

## F3 aurora 3D GL layer (ANDROID worktree `android-parity-wt`, rama `feat/parity-desktop`) - hecha, gate de coordinacion

- Objetivo: capa GL ES 3.0 consumiendo `AuroraGeometry.buildOval` (interfaz fija, otra sesion la escribe), HUD flag OFF default, wiring en `GlobeRenderer`. Sin commit/push/emulador.
- Hecho (2026-12-11): `AuroraRenderer.kt` NUEVO (shader/VAO/VBO, aditivo GL_ONE/GL_ONE, depth test ON + mask OFF, estado GL restaurado, VBO rellenado con glBufferData por update, no dibuja sin geometria); `GlobeRenderer.kt` (aurora flag OFF default + auroraValues/w/h/altitudeRe/opacity, init/release en ciclo, drawAurora entre volumen y atmosfera, setShowAurora/setAurora/disposeAuroraLayer); `HudStore.kt` + `HudPanel.kt` (flag aurora3dEnabled OFF default + AuroraSection con Switch).
- Verificado: `gradlew compileDebugKotlin` **exit=0** con un STUB temporal de `AuroraGeometry` (interfaz fija supuesta). Sin el stub, unico error = `Unresolved reference 'AuroraGeometry'` en AuroraRenderer.kt (lineas 6/77): la pieza ausente es el objeto real del WORKER. Stub eliminado tras verificar.
- Coordinacion pendiente: que la sesion WORKER aterrice `AuroraGeometry.kt` (paquete `com.valledemena.ionosphere.core`) antes del merge; luego `assembleDebug` completo con ambos y re-verificacion.
- Review: GLM_REVIEW.md relayed -> `C:\Users\unknown\Desktop\INTERCAMBIO\work\GLM-MESSAGE-20261211-182728.md`. DONE format `DONE GLM-AURORA-GL | ficheros: AuroraRenderer.kt (new) + GlobeRenderer.kt + HudStore.kt + HudPanel.kt | resumen 1 linea`.
- No commit/push. Arbol: 4 ficheros propios + 2 ajenos (MoonRenderer/StarfieldRenderer) de la otra sesion, intactos.

## BUG HUNT 2026-12-10 - COMPLETO (2026-12-11), salvo HOLDs

- Objetivo: un PR pequeno por hallazgo de `whiteboard/glm_bug_report_20261210.md`, CI 3/3 y GO de GLM antes de mergear. Sin commit/push/merge sin GO explicito.
- Mergeados en este lote: #183 P2-1 smFrameTierra, #184 P2-14 IDW valid=false, #185 P2-15 topsideTecSegment, #186 P2-16 modipAt NaN, #187 P2-19 fieldNed isfinite, #188 P2-20 contrato de orden ascendente, #189 P2-28 posToLatLon zero guard, #190 P3-3 aurora gridStats, #191 P3-4 isoToEpoch calendario. Todos los hallazgos P0/P1/P2/P3 del informe resueltos o cancelados como falso positivo.
- Master: merge de #191 = `44707d0`, merge de #192 T-4 = `2592394`, merge de #193 (prereg P1-1) = `8b97b9d`.
- P1-1 CERRADO: #194 MERGED (`4c6e3cd`, base `8b97b9d`). Commits `bbeb37a` (codigo+test) y `1f8c16e` (GLM revierte la edicion del prereg: los preregistros historicos son INMUTABLES; la resolucion V/A va en el PR y en HANDOFF_LOG). Codigo: `kB0nT=-29350`, `std::fabs(kB0nT)` en `bEff_nT`, call site v2 `C=+1`, tooltip `Norte(+z)`, gates A1/A2/A3 en `test_fieldline_model_df` (target compila `src/Utils/Igrf.cpp`). DONE relay: CLI local (delivery steer, msg_2656178a) + `whiteboard/glm_done_P1-1.md`.
- Verificacion #194: CI 3/3 VERDE sobre 1f8c16e (TSan 3m57s, Windows MSYS2 5m34s, ctest 3m24s; run 48788053439). Local: `test_fieldline_model_df` ALL OK (A1 -7337.500 nT, A2 d=+56897.93, A3 max|dp|=0.0); smoke OFF hash `a1aeaf26cd736994` identico, ON `9baafe3e47579bba` (cuenta 14992/192/32 identicos; cambio solo por fase de decimacion); ctest 112/112 PASS, 1 skipped (golden_gl NO MEDIBLE); encoding LIMPIO.
- Siguiente: NINGUNO. GLM decidio el 2026-12-11 **NO PR-B** (A5 es diagnostico, no gate) y **no abrir mas PRs** hasta que se pida. Trabajo en standby.
- HOLD: solo DW.74 fisico (bloqueado, decision del usuario 2026-12-09). T-4 y P1-1 CERRADOS.
- Regla (GLM 2026-12-11): preregistros de `docs/` INMUTABLES tras merge; resolucion V/A en PR + HANDOFF_LOG.
- Canal de aviso a GLM (GLM 2026-12-11): CLI local `opencode-cli.exe api POST /api/session/ses_ef515a973ffeXydCVmjLVzEjgR/prompt --data "{\"text\":\"...\"}"` (descubrir credenciales solo, no curl con password). Fallback: `whiteboard/glm_outbox.md` + `whiteboard/glm_done_<ID>.md`. Formato DONE: `DONE <ID> | PR #N | CI | resumen | pendiente`. No mergear nosotros mismos.
- Working tree: ~41 artefactos sin commitear ajenos (whiteboard/, builds, INTERCAMBIO/, android*/) intactos.


## Estado actual (2026-12-04, OpenCode)

- **Base**: `origin/master = 04370df7a43233cbd33da8c086ebb19e66fa4a51` (2026-12-08T21:48:32+01:00; PRs #111-#119 mergeados).
- **Sesi?n activa**: `ses_ef515a973ffeXydCVmjLVzEjgR` ("DEEPSEEK V4.1 FLASH"), proyecto `C:\Users\unknown\Desktop\ionosphere-live-3d`.

## DW.86 ? L?nea de campo dipolar param?trica (modelo)

- **Pre-registro PR #92**: MERGED squash `ee1589272c57ad2230931c6c26a300b9411a7bfd` (doc-only, `docs/DW.86-PRERREGISTRO.md`). C1-C10 incorporadas, V/A CONFORME CONDICIONADO, GO usuario.
- **PR #93 (DW.86-PR1, pura, sin GL)**: MERGED squash `881063b9d1950287c4fd2753bc0720c1fc426c03`. `swt::sampleDipoleFieldLine` (SM, `r=L*cos^2(lambda)`, `phi` constante) + `test_dipole_fieldline` G1/G3/C4. V/A SIN BLOQUEANTES, CI verde, GO usuario.
- **PR #94 (DW.86-PR2, wiring/render flag OFF)**: MERGED squash `5a2a5de5da2daf1906afb14f59149ca1c4a845f8`. `cuspFieldLineMode` OFF por defecto (sim/app/river/command). ON genera l?neas Tierra v?a sampleDipoleFieldLine y dibuja GL_LINES overlay; independiente de `cuspVisualMode` (fix B2). B1: sin u_rot falso en shader base (overlay ya en world/Tierra). B4: guards VAO/VBO per-draw. V/A SIN BLOQUEANTES, CI 46987549493 verde, ctest 87/87 pass + skip `ebro_parse` 77, GO usuario.
- **Honestidad**: l?nea de campo dipolar param?trica (modelo), **no** trayectoria cin?tica/MHD/medida. No cierra DW.74, no PASS visual/f?sico/global. No reetiqueta P4b/P4d. Flag OFF por defecto.

## Verificaci?n

- Local PR2: `ctest 87/87 PASS, 1 skipped ebro_parse (SKIP 77), 0 failures` (build-dw86pr2, Release, MSYS2 UCRT64).
- CI PR #93: 46973899917/46977270628 green. CI PR #94: 46982097365/46987549493 green.

## Deudas / notas

- **B3 (segura, no bloqueante)**: `fieldLineTierra` usa posici?n actual de part?cula -> SM; `sampleDipoleFieldLine` valida C1 y devuelve NO MEDIBLE si fuera de L-shell. No se almacena `pEntrySm` capturado.
- **PR #92 preregistro** sigue OPEN (doc-only) - puede cerrarse/mergearse seg?n flujo del usuario; no bloquea PR1/PR2 ya mergeados.
- **DW.74 P1c PR #80** OPEN/NO CONFORME (`realInWindow=0`), sin merge.
- Deudas previas activas: `cusp::footPoint` hardcoded sun (DW.74), contrato SM/GSM/Tierra end-to-end no completamente cerrado, `smToTierra`/marcos profundos A-F4/A-F5 notas.

## DW.86 smoke visual (2026-12-03)

- Smoke FBO 640x360 (fixture p4b_visual): OFF `fieldSeg=0 draws=4`, ON `fieldSeg=192 draws=5` (8 capturadas x 24 seg), `cuspVisual=1`, `cuspFieldLineMode` toggled. Evidencia: `whiteboard/dw86-smoke-01.md`, `whiteboard/dw86_smoke_off.png`, `whiteboard/dw86_smoke_on.png`.
- Etiqueta: evidencia visual de overlay dipolar param?trico (modelo), **no** cin?tica/MHD/medida. No PASS visual/f?sico/global, no cierra DW.74.

## DW.74-DA — Diagnóstico D1 (GLM 2026-12-04, observabilidad)

- D1 confirmado: `cusp::footPoint` hardcodeaba `sun=(1,0,0)`. Evidencia en `docs/DW.74-DA-DIAG-PRERREGISTRO.md`, `tests/test_dw74_da_diag.cpp`.

## DW.74-DB — Fix marco pie declarado (sol vivo) (2026-12-04, GO usuario)

- **Cambio**: `cusp::footPoint(float mlatDeg, const MagFrame& f, const glm::vec3& sunDir)` usa marco/sun vivos; fallback a `f.u` si sun paralelo a m. `SolarWindRiverSim` pasa `frame,sunDir_`. `test_cusp_capture` actualizado. Sin cambio RNG/física/render/transporte.
- **Baseline preservado**: sun=+X + IGRF2025 => mismo resultado (test_cusp_capture 0 fallos, N_cap en banda, SHA OFF).
- **D1 fix verificado**: `test_dw74_da_diag` ALL OK; con sun=+Y, declared foot construido con sol vivo => MLT coherente por construcción, sim `captured=9 tested=376` (antes D-B era 0). inWinReal partículas sigue 0 (métrica P1b, esperada).
- **Regresión**: `test_p1_inwindow` 0 fallos; `test_p1d_foot_window_diag` ALL OK (mismos contadores: captured=9 tested=376 inWinDeclared=0 footMeas=9 footInWin=0).
- **Honestidad**: corrige marco del pie declarado; **no** hace captura física, no cierra DW.74, no PASS físico/visual/global. Captura sigue modelo paramétrico declarado.
- **Artefactos**: `docs/DW.74-DB-PRERREGISTRO.md`, `src/Utils/SolarWindCusp.h`, `src/Ionosphere/SolarWindRiverSim.h`, `tests/test_cusp_capture.cpp`.

## DW.87-DF PR1 — MERGED (2026-12-04, pure model, sin GL)

- **PR #99**: MERGED squash `582e10763a84d0cda471d3931bca8a6e7d7e1334` (2026-12-03T22:49:55Z). CI verde (ctest PASS, TSan PASS). GO usuario.
- **Contenido**: `FieldLineModel.h` (dipolo axial SM + `B_eff*z_SM` signed, RK2, closed/openTail/tail/neutral), prereg+addendum V/A, `test_fieldline_model_df`, CMakeLists. Puro, sin GL/wiring/render/captura/RNG.
- **Honestidad**: modelo analítico 1er orden, no dato medido, no Tsyganenko, `B_eff` no IMF. No PASS físico/visual/global.

## DW.87 PR2 — MERGED (2026-12-04, overlay GL, flag OFF)

- **PR #100**: MERGED squash `49784936d11366e48c36b9cb47dcc0eef1196557` (2026-12-04T00:34:56Z). CI verde (ctest PASS, TSan PASS). GO usuario.
- **Contenido**: MagnetosphereLayer `fieldLineV2` (OFF default, B_eff norte C=1 declarado, semillas fijas, SM->Tierra->engine, GL_LINES), App wiring/config/UI, prereg, smoke FBO. No captura/RNG.
- **Honestidad**: modelo analítico 1er orden, no dato medido, B_eff no IMF. Sin apertura polar/cúspide afirmada. No PASS físico/visual/global.

## DW.87 PR3 — MERGED (2026-12-04, separatriz/cúspide declarada, flag OFF)

- **PR #101**: MERGED squash `ff8c1aa55d696d71bb7a1760a6c0ce73a65246d7` (2026-12-04T01:29:19Z). CI verde (ctest PASS, TSan PASS). GO usuario.
- **Contenido**: `fieldLineV2` usa B_eff sur (`C=-1`, declarado) con clasificación trazador: cerrada naranja / separatriz-like cian. Contadores `v2ClosedCount/v2SepCount`. Semillas `r={3,5,7,9,11,13,15} R_E`. Prereg, tooltip App, smoke extendido. Sin captura/RNG/DW.74.
- **Honestidad**: modelo analítico 1er orden, no dato medido, `B_eff` no IMF. Clasificación construcción de trazador, no topología medida. No apertura polar/cúspide real afirmada. No PASS físico/visual/global.

## DW.87 PR4 — MERGED (2026-12-04, cobertura meridiana, flag OFF)

- **PR #102**: MERGED squash `c0bee75460da905805715fe9d9a400427e79840d` (2026-12-04T02:11:56Z). CI verde (ctest PASS, TSan PASS). GO usuario.
- **Contenido**: 4 meridianos SM (noon/midnight/dawn/dusk) para semillas v2. Mismo modelo B_eff sur C=-1, clasificación, flag OFF. Sin captura/RNG/DW.74.
- **Honestidad**: modelo 1er orden, no dato medido, B_eff no IMF. Sin apertura polar/cúspide real. No PASS físico/visual/global.

## DW.74-DC-P1 PR1 — MERGED (2026-12-04, observabilidad, sin cambio captura)

- **PR #103**: MERGED squash `89f3867317e9ad123da70f4945856eebc1f66eb7` (2026-12-04T02:51:06Z). CI verde tras fix platform-robust (ctest PASS, TSan PASS). GO usuario.
- **Contenido**: obs aditiva `testedMouthDistN/S` en `SolarWindRiverSim` (proxy boca declarado: `footDir(Lambda_c,MLT12)*r0_shue`, N/S, mundo). Sin cambio RNG/captura. Test + prereg.
- **Obs clave (fixture Bz=-5 Dp=2 sun+X 600 pasos, UCRT64)**: baseline `captured=9 tested=376 inWinReal=0`; `minD=2.454RE (i=327 S), near<1.5=0 near<2.0=0 near<3.0=6 near<5.0=38`. Conteos exactos platform-sensibles; determinismo/invariantes son el gate.
- **Honestidad**: boca proxy geométrica declarada, no medida física. DW.74 sigue pausado como físico. No PASS físico/visual/global.

## DW.74-DC-P1 PR2 — MERGED (2026-12-04, kernel geométrico, flag OFF)

- **PR #104**: MERGED squash `1574b1664d98603bf4561a694edb31a239bb7ab5` (2026-12-04T03:31:02Z). CI verde (ctest PASS, TSan PASS). GO usuario.
- **Contenido**: `cuspMouthCaptureMode` OFF por defecto. ON: kernel `w(d)=clamp(1-d/R,0,1)`, R=5 RE, FcapMouth=1.0 (declarado, medido pre-fijación), reemplaza `inWindow+kFcap`. OFF preserva legacy. pEntrySm diferido.
- **Honestidad**: proxy/kernel/fracción declarados, no físicos. ON cambia RNG (declarado). DW.74 pausado como físico. No PASS físico/visual/global.

## DW.74-DC-P1 PR3 — MERGED (2026-12-04, pEntrySm, flag OFF)

- **PR #105**: MERGED squash `1bbe81c9f203a5cc5f517f3596ed868f4d9311e9` (2026-12-04T03:58:57Z). CI verde (ctest PASS, TSan PASS). GO usuario.
- **Contenido**: guarda `entrySm/hasEntrySm` en captura mouth ON; `computeFootprints` y `fieldLineTierra` usan entrySm cuando ON+hasEntrySm. OFF sin cambio.
- **Honestidad**: D6 dipolo puro desde boca puede dar pies ~85° (modelo declarado). No PASS físico/visual/global. DW.74 pausado.

## DW.74-DD-P2 PR1 ? MERGED (2026-12-04, guiado declarado, flag OFF)

- **PR #106**: MERGED squash `21dd007bbe1e08902513fc97dda413245003ed48` (2026-12-04T04:21:26Z). CI verde (ctest PASS, TSan PASS). GO usuario.
- **Contenido**: `cuspMouthGuidanceMode` OFF por defecto. ON: nudge determinista en c?scara diurna `rShue*0.98..1.30` hacia boca proxy m?s cercana, clamp, sin RNG/GL. Prereg + test.
- **Honestidad**: guiado declarado, no MHD, no campo integrado. No PASS f?sico/visual/global. DW.74 pausado.

## DW.74-DE-P1 ? MERGED (2026-12-04, funnel overlay declarado, flag OFF)

- **PR #107**: MERGED squash `f9359b77a6f8fe95f549916f618b71bdd2e9a4f6` (2026-12-04T13:58:45Z). CI verde (ctest PASS, TSan PASS). GO usuario.
- **Contenido**: `mouthFunnel_` OFF por defecto; overlay GL_LINES declarado hacia boca proxy N/S. App wiring/UI. Smoke FBO. Sin cambio sim/RNG/captura/transporte/f?sica.
- **Honestidad**: funnel declarado, no MHD, no campo integrado, no f?sica/trayectoria real. No PASS f?sico/visual/global. DW.74 pausado.

## DW.74-CHAIN-MEASURE-P1 ? MERGED (2026-12-04, test-only)

- **PR #108**: MERGED squash `d394c45c06d4a1760a7b7d6a25d1c0104902876a` (2026-12-04T16:18:14Z). CI verde (ctest PASS, TSan PASS). GO usuario.
- **Medici?n clave (fixture declarado)**: OFF `9/376 inWin=0 withEntry=0 footMeas=9 mlat 78.32-83.95?`; MOUTH_ON `11/373 withEntry=11 footMeas=11 mlat 77.10-87.21?`; MOUTH+GUIDE_ON `8/370 withEntry=8 footMeas=8 mlat 79.74-83.95?`. Cadena coherente; pies ~77-88? (D6, dipolo puro/modelo), no c?spide f?sica ~74?.
- **Honestidad**: medici?n modelo declarado. No PASS f?sico/visual/global. DW.74 pausado.

## DW.74-CHAIN-ACTA ? MERGED (2026-12-04, doc-only)

- **PR #109**: MERGED squash `a44a1b86c971d5b7b4af9d93887fc69358558622` (2026-12-04T16:29:50Z). CI verde. GO usuario.
- **Contenido**: `docs/DW.74-CHAIN-ACTA-20261204.md` consolidando PR #103-#108, medici?n y D6.

## Validaci?n visual manual (2026-12-04, usuario)

- Usuario ejecut? build limpio `origin/master=a44a1b86` (`C:\Users\unknown\AppData\Local\Temp\opencode\dw74-visual-wt\build\ionosphere-live-3d.exe`).
- Reporte usuario: con 4 toggles ON (`Field lines v2 (B_eff model)`, `Cusp mouth funnel (declared)`, `Solar wind river`, `Thick field lines`) se ven l?neas de campo y, con funnel ON, dibujos adicionales que apuntan a polos magn?ticos. Variables Bz/Dp/speed no anotadas.
- Etiqueta: **observaci?n visual reportada por usuario, no screenshot verificada por agente, no PASS f?sico/visual/global**.

## DW.74-DF-P1 ? MERGED (2026-12-07, medici?n criterio independiente, test-only)

- **PR #110**: MERGED squash `20c950be08202c143bf4777b1bbffb5a1e27018a` (2026-12-07T00:40:10Z). CI verde. GO usuario.
- **Resultado (fixture declarado)**: `Lambda_c=74?`; `captured=11 withEntry=11 footMeas=11 finite=11`; `mlatAbs min=77.105 median=82.668 max=87.208`; `inBand(|mlat-Lambda_c|<=10?)=9/11 (81.82%)` => **DF-P1 criterion PASS (banda laxa ?10?)**.
- **Honestidad**: PASS solo criterio DF-P1 laxo. **No PASS f?sico/visual/global DW.74**. Distribuci?n sesgada alta (mediana 82.7?, max 87.2?), D6. Banda ?10? amplia/declarada.

## Pendiente / siguiente paso

1. **PR #98-#110 mergeados**. Base `origin/master=20c950be`.
2. **DW.74 sigue pausado como f?sico**.
3. **Siguiente recomendado**: pausa. Un criterio m?s estricto (?5?/mediana centrada) probablemente FALLAR? con el transporte dipolo puro actual y requerir?a cambio de transporte/mapeo (territorio DW.74 f?sico) con prereg+V/A+GO.

## Prompt para siguiente agente

Continuar desde `origin/master=20c950be`. DF-P1 laxo PASS (81.82% en ?10?, mediana 82.7?) pero NO PASS f?sico/global; D6 persiste. Recomendado pausa. Si se retoma: prereg nuevo para criterio estricto + cambio transporte, V/A+GO.

## Plan de mejoras IMP (2026-12-09)

- **IMP-1 + IMP-2 MERGED (#125)**: README sin conteos duplicados (apunta a este HANDOFF) y job CI Windows (MSYS2 UCRT64) con build completo + tests de datos; CI verde 3/3 (Windows 5m11s).
- **Siguientes**: IMP-3 (auditoria atomicidad caches), IMP-4a/b/c (descomponer App.cpp por pasos), IMP-5 (GL headless CI), IMP-6 (frame-time), IMP-7 (Magnetosphere dirty por seccion). Plan: `whiteboard/IMPROVEMENT-PLAN-20261209.md`.
- Base: `origin/master = ca076dd`.

## Revisi?n completa del programa (CROSS) - 2026-12-08, OpenCode

- **PRs mergeados sobre 20c950be**: #115 A1 (GL shutdown/context-safe), #116 C2 (shader leak), #114 A3 (Shue/TF NaN-inf guards), #112 A6 (TecCache epoch/replace Windows), #119 B3 (FetchGate 429 edge tests), #111 A5 (FetchState parse estricto), #118 B1 (FetchState save tmp/cleanup; conflicto con #111 resuelto), #113 A2 (Aurora stale/invalid), #117 B2 (Aurora Ovation parse; rebase sobre #113).
- **Documentos**: `whiteboard/review_program_plan_20261207.md`, `whiteboard/review_action_plan_20261207.md` (matriz actualizada a MERGED), `whiteboard/review_synthesis_20261207.md`, entregas `whiteboard/review_{arquitecto,verificador,worker}_20261207.md`.
- **Pendiente accionable**: ninguno del programa de revision. C3 MERGED (#121), E3 MERGED (#123), C4 MERGED (#124). E1/E2 cerrados como NO-OP documentado (no hay expectativa de command surface; conteos solo en preregs historicos). Base actual `origin/master = e850321`.
- **Restante**: A4/D1 (DW.74 fisico) - **limitacion declarada**: usuario eligio opcion (c) el 2026-12-09 (no tocar; analisis en `whiteboard/A4-D1-DECISION-20261209.md`). Solo se retomaria con criterio fisico nuevo + prereg + GO.
- **Validacion integracion master (2026-12-08, Windows)**: build 415/415; ctest 98/98 PASS, 1 skipped (`ebro_parse`, SKIP 77 = NO MEDIBLE).
- **Bloqueado**: A4/D1 DW.74 f?sico (D6) - requiere prereg nuevo + criterio V/A independiente + GO.
- **Honestidad**: sin PASS f?sico/visual/global; flags nuevos OFF por defecto. No se re-ejecut? ctest completo sobre el master mergeado en esta entrada; la verificaci?n fue por PR (CI verde + V/A local en worktree).

## Estado 2026-12-10 (OpenCode)

- **origin/master = 0c0ce95**. Plan maestro y revision completa CERRADOS.
- Ultimos merges: TOUR v2 (#149/#150/#151/#152/#157/#162), Luna texturizada 3D (#158/#160),
  circuito HF (#158/#159), estrellas/fondo + physical sky (#162), lote UX (#161),
  fixes Es 3D (#154), sondas (#155), log (#156), M-10 (#147).
- **Pendiente declarado**: Path slice (reproducir con volumen valido + par de estaciones A/B);
  M-15 diferido; DW.74 fisico = limitacion declarada (decision (c)).
- Flujo de trabajo: PR pequeno + CI 3/3 (Ubuntu ctest, TSan, Windows MSYS2) + GO.
