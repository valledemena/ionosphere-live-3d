# DW.82-AF4 ? Pre-registro: AuroraCurtains fieldAxis_ usa dipoleAxisEngine2025

- **Slice**: bugfix A-F4 (bug-hunt-01, MEDIA, impacto hip?tesis).
- **Base**: `origin/master` post #87.
- **Problema**: `AuroraCurtains` calculaba `fieldAxis_` desde `igrfFull(kIgrfEpoch,0,0,0)` forzando `z=0`, no consistente con `igrfdip::dipoleAxisEngine2025()` (fuente ?nica App/Magnetosphere/VanAllen).
- **Cambio**: `fieldAxis_ = igrfdip::dipoleAxisEngine2025()`; quitar c?lculo ad-hoc. Include `Utils/IgrfDipole.h`.
- **No-cambio**: OVATION byte-id/output no se toca; sin RNG/shaders nuevos. Cambia alineaci?n visual de curtains hacia dipolo IGRF g1 consistente ? mejora de consistencia, no PASS visual reclamado.
- **Gates**: ctest completo 86/86 + skip 77. `test_dipole_axis` cubre la fuente. GL/headless visual no gateable aqu?.
- **Honestidad**: fix de consistencia de marco; impacto visual hip?tesis?mejora esperada, no verificada visualmente en este slice.
