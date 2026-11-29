# DW.45 — Captura de pantalla en proceso (tecla F9)

Estado: PRE-REGISTRO. Base `origin/master = 439b12f522bbbd92c56b13e13ae238e1e63ffcf1`. Worktree `ionosphere-dw45-capture`.

Declaración: el código se inició antes del veredicto, como en DW.37/DW.42/DW.43.

## 1. Problema medido

- `CopyFromScreen` falla con "Controlador no válido"; `PrintWindow` devuelve blanco.
- `ffmpeg -f gdigrab -i desktop` falla (error 5); por título captura un PNG **negro** (YAVG=16) porque esta sesión no tiene acceso al escritorio.
- Por eso los criterios visuales de V5a/V5b/V7/V10b/V11/V12/V4/V6 quedaron PARCIALMENTE NO VERIFICADOS.

## 2. Cambio propuesto

- Tecla **F9** (anti-rebote) pone `captureRequested`; al final de `render()` se hace `glReadPixels(GL_BACK)` del framebuffer por defecto, se voltea verticalmente y se escribe `captures/app_AAAAMMDD_HHMMSS.png` con `stb_image_write` (ya vendido en `libs/stb`).
- Log `[Capture] <path> ok=<n> 1280x720`.
- Sin draws nuevos, sin cambios de render ni shaders; cuando no se pulsa F9 el coste es una comprobación booleana por frame.

## 3. Criterio

1. build rc=0; `ctest` rc=0 con 68 tests; tests y shaders sin diff.
2. Grep de `GLFW_KEY_F9`, `glReadPixels`, `stbi_write_png` y del log.
3. Verificación real con sonda temporal que fuerza `captureRequested`: PNG creado, >100 KB, dimensiones 1280×720 y `ok=1`; sonda restaurada.
4. Coste: 0 draws → `DRAW_GATE` no aplicable; frame completo NO MEDIBLE por DW.38-V4; veredicto PARCIAL.

@IMPLEMENTADOR
