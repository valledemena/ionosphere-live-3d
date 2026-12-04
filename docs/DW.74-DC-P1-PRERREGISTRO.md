# DW.74-DC-P1 PR1 — PRE-REGISTRO (observabilidad captura geométrica boca, sin cambio de comportamiento)

**Estado**: PRE-REGISTRO. Sin merge sin V/A+GO. Sin PASS físico/visual/global.

## Objetivo

Medir, sobre el modelo actual (SolarWindRiverSim + DW.74-DB, marco pie vivo), cuántas partículas pasan cerca de las bocas cúspide norte/sur (aproximadas) y definir bandas de construcción para una futura captura geométrica kernel w(d). **Sin cambiar** la lógica de captura actual, sin RNG nuevo, sin cambio de `tested/captured` salvo contadores de observabilidad opcionales con flag OFF.

## Contexto (honesto)

- GLM D-C propone: reemplazar captura “RNG sobre ventana declarada testeada” por probabilidad condicionada a proximidad geométrica a boca del funnel (kernel w(d), d a boca, radio declarado ~1.5–2 R_E), guardar pEntrySm. También menciona “disco 16 RE”.
- El transporte actual sigue siendo modelo dipolo puro desde posición del río (DW.69/DW.86); los pies “dispersos” son esperables por construcción. No se afirma captura física.
- Este PR1 es **solo observabilidad**: histograma/contadores de distancia mínima (o proxy) a bocas declaradas, para fijar bandas de fixture medido antes de tocar captura.

## Definiciones a fijar en V/A (antes de implementar)

- Bocas norte/sur declaradas: posición aproximada en SM/marco del modelo (p.ej. cercanas a mlat cúpula ±74°, MLT 12, r en magnetopausa Shue `r0(θ≈0)` o valor declarado). Debe quedar explícito: **aproximación geométrica declarada**, no ubicación medida de reconexión.
- Métrica d: distancia 3D en el marco de trabajo usado por el test/obs (SM o Tierra/modelo coherente). Definir y medir.
- Umbrales declarados para observación: p.ej. d < 1.5 RE, < 2.0 RE (banda de construcción), reportados por cuenta.
- Ventana temporal: N pasos de fixture (p.ej. 600, igual que tests P1) con Bz/Dp/sol fijos declarados.

## Criterios V/A

1. **Sin cambio de comportamiento**: con flag OFF, `captured/tested/footprints` idénticos a baseline (byte-id donde aplique).
2. **Observabilidad determinista**: misma semilla/entrada => mismas cuentas/histograma.
3. **No NaN/Inf** en métricas.
4. **Fixture documentado**: parámetros, umbrales, conteos esperados (o rangos) medidos en máquina y fijados como “banda de observación” (no física).
5. **ctest/TSAN verde**; no reabre DW.74 físico.

## Fuera de alcance

No cambia captura/RNG/física del río. No implementa P0b disco 16RE ni kernel w(d) en este PR1. No afirma física/medida. No PASS físico/visual/global.

## Riesgos

- Definir “boca” mal puede dar métricas inútiles; mitigar con prereg preciso y revisión antes de implementar.
- Costo pequeño de contadores; mantener OFF por defecto.

## Siguiente (si PR1 GO/merge)

PR2: definir kernel w(d) + fixture banda N_cap derivada del histograma PR1; PR3: aplicar a captura con guards determinismo/RNG documentados y gates OFF byte-id.