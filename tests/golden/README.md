# Golden images (M-8)

Los ficheros `.rgba` de este directorio son bytes crudos RGBA8 de un render
GL, usados por `test_golden_gl` con tolerancia declarada (media <= 1.0,
p99 <= 8 sobre 0-255).

Regla de procedencia: **el golden se genera en el MISMO entorno que valida**
(CI Ubuntu, Xvfb + Mesa llvmpipe), nunca en una GPU local. Flujo:

1. Si falta el golden, el test escribe `build/golden_candidate_*.rgba` y
   devuelve 77 (ctest SKIP = NO MEDIBLE, nunca PASS).
2. El job de CI sube el candidato como artefacto `golden-candidate`.
3. Se descarga el artefacto y se comitea aqui en un PR aparte; desde entonces
   el test compara contra el golden.

Si el render cambia a proposito, se regenera el golden con el mismo flujo y se
justifica en el PR. Un cambio de driver/llvmpipe puede mover los bytes: la
tolerancia declarada decide, y si no basta se sube con preregistro, no a ojo.
