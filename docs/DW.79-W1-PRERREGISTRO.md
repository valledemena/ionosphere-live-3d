# DW.79-W1 ? Pre-registro: lifecycle GL shutdown + resolveFbo check

- **Slice**: W1/W2/W6 (plan-verify-01 / bug-hunt).
- **Base**: `origin/master` (post #83 merge).
- **Problema**: W1/W2 destructores GL pod?an ejecutarse tras `glfwTerminate()` porque `delete impl` ocurre despu?s; swRiver/auroraCurtains/lowerLayers/midLayers/helio/helioProbes no se destru?an expl?citamente en shutdown. W6 `initMsaa()` no verificaba completitud de `resolveFbo`.
- **Cambio**: destroy expl?cito de swRiver, auroraCurtains, lowerLayers, midLayers, helio, helioProbes en `App::shutdown()` antes de ImGui/GLFW teardown. A?adir check `glCheckFramebufferStatus` para `resolveFbo` en `initMsaa()`.
- **No-cambio**: sin cambio de render/physics/comportamiento en runtime normal; solo teardown seguro y validaci?n FBO.
- **Gates**: compila; ctest completo; CI verde. Validaci?n manual de cierre limpio es deseable pero no gateable en CI headless.
- **Honestidad**: fix de lifecycle/robustez; no PASS visual.
