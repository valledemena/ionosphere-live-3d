// IMP-4c: bucle principal y actualizacion por frame de App, extraidos de App.cpp.
#include "AppImpl.h"

void App::run() {
    while (!glfwWindowShouldClose(window)) {
        // M0.1: resize diferido (el callback solo encola; aqui hay contexto).
        const int pendingW = g_pendingResizeW.load(std::memory_order_relaxed);
        const int pendingH = g_pendingResizeH.load(std::memory_order_relaxed);
        if (pendingW > 0 && pendingH > 0 && (pendingW != winW || pendingH != winH))
            recreateRenderTargets(pendingW, pendingH);

        float currentFrame = (float)glfwGetTime();
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;
        impl->time = currentFrame;

        impl->watchVolMs = 0.0;
        impl->watchBundles = 0;
        const double tPh0 = glfwGetTime();
        glfwPollEvents();
        processInput();
        const double tPh1 = glfwGetTime();
        update(deltaTime);
        const double tPh2 = glfwGetTime();
        // Ruling 194: con la ventana minimizada se suspende render/present
        // (swapchain enferma tras oclusión; el pump, update e hilos siguen).
        // Sleep para no girar en vacío; el watchdog sigue armado.
        const bool iconicFrame = glfwGetWindowAttrib(window, GLFW_ICONIFIED) ? true : false;
        double tPh3 = tPh2, tPh4 = tPh2;
        if (!iconicFrame) {
            render();
            if (impl->exportReq) {
                impl->exportReq = false;
                doExportFrame(impl->mapVariable, impl->tecLayer.getGrid(), winW, winH);
            }
            tPh3 = glfwGetTime();
            glfwSwapBuffers(window);
            tPh4 = glfwGetTime();
        } else {
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
            tPh3 = tPh4 = glfwGetTime();
        }
        // UI-117C: watchdog de stalls >250 ms a stderr (tag propio, nunca [LGDC]).
        const int focusedNow = glfwGetWindowAttrib(window, GLFW_FOCUSED) ? 1 : 0;
        const int iconicNow = glfwGetWindowAttrib(window, GLFW_ICONIFIED) ? 1 : 0;
        if (impl->watchFocused < 0) {
            impl->watchFocused = focusedNow;
        } else if (focusedNow != impl->watchFocused) {
            impl->watchFocused = focusedNow;
            fprintf(stderr, "[WATCHDOG] focus %s (iconified=%d)\n", focusedNow ? "gained" : "lost", iconicNow);
        }
        const double msTotal = (tPh4 - tPh0) * 1000.0;
        // M-7: frame-time por etapa (OFF por defecto). p50/p95 a stderr cada 10 s.
        if (impl->frameStatsEnabled) {
            if (impl->frameStatsLastPrint == 0.0) impl->frameStatsLastPrint = tPh4;
            impl->frameSamples.add((float)((tPh1 - tPh0) * 1000.0),
                                   (float)((tPh2 - tPh1) * 1000.0),
                                   (float)((tPh3 - tPh2) * 1000.0),
                                   (float)((tPh4 - tPh3) * 1000.0),
                                   (float)msTotal);
            if (tPh4 - impl->frameStatsLastPrint >= 10.0) {
                impl->frameStatsLastPrint = tPh4;
                auto stat = [](std::vector<float> v, float& p50, float& p95) {
                    if (v.empty()) { p50 = p95 = 0.0f; return; }
                    std::sort(v.begin(), v.end());
                    p50 = v[v.size() / 2];
                    p95 = v[(std::size_t)((v.size() - 1) * 0.95)];
                };
                float po50, po95, up50, up95, re50, re95, sw50, sw95, to50, to95;
                stat(impl->frameSamples.poll, po50, po95);
                stat(impl->frameSamples.update, up50, up95);
                stat(impl->frameSamples.render, re50, re95);
                stat(impl->frameSamples.swap, sw50, sw95);
                stat(impl->frameSamples.total, to50, to95);
                fprintf(stderr,
                        "[FRAMESTATS] n=%d poll %.1f/%.1f update %.1f/%.1f render %.1f/%.1f swap %.1f/%.1f total %.1f/%.1f ms (p50/p95)\n",
                        (int)impl->frameSamples.total.size(), po50, po95, up50, up95,
                        re50, re95, sw50, sw95, to50, to95);
                impl->frameSamples.clear();
            }
        }
        if (msTotal > 250.0) {
            fprintf(stderr, "[WATCHDOG] stall %.0fms (poll %.0f update %.0f render %.0f swap %.0f) focused=%d iconified=%d vol=%.0fms bundles=%d\n",
                    msTotal, (tPh1 - tPh0) * 1000.0, (tPh2 - tPh1) * 1000.0, (tPh3 - tPh2) * 1000.0, (tPh4 - tPh3) * 1000.0,
                    focusedNow, iconicNow, impl->watchVolMs, impl->watchBundles);
        }
    }
}

void App::processInput() {
    // DW.45: F9 guarda un PNG del framebuffer por defecto (sin depender
    // del escritorio; gdigrab da negro en este entorno).
    const bool f9 = glfwGetKey(window, GLFW_KEY_F9) == GLFW_PRESS;
    if (f9 && !impl->captureHeld) impl->captureRequested = true;
    impl->captureHeld = f9;

    // Cinema (C): solo auto-rotacion. Hide UI (H): oculta todo (opcion aparte).
    bool cDown = glfwGetKey(window, GLFW_KEY_C) == GLFW_PRESS;
    if (cDown && !impl->cPrev) {
        impl->cineMode = !impl->cineMode;
        snprintf(impl->hintMsg, sizeof(impl->hintMsg), "CINEMA %s - press C to exit",
                 impl->cineMode ? "ON" : "OFF");
        impl->cineHintUntil = (float)glfwGetTime() + 4.0f;
    }
    impl->cPrev = cDown;
    bool hDown = glfwGetKey(window, GLFW_KEY_H) == GLFW_PRESS;
    if (hDown && !impl->hPrev) {
        impl->hideUI = !impl->hideUI;
        if (impl->hideUI) {
            snprintf(impl->hintMsg, sizeof(impl->hintMsg), "UI HIDDEN - press H to restore");
            impl->cineHintUntil = (float)glfwGetTime() + 4.0f;
        }
    }
    impl->hPrev = hDown;
    // S-1 export (E): solo arma el flag; el volcado corre tras render()
    // (frame completo en el default framebuffer, antes del swap).
    bool eDown = glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS;
    if (eDown && !impl->ePrev) {
        impl->exportReq = true;
        snprintf(impl->hintMsg, sizeof(impl->hintMsg), "EXPORT QUEUED - dumping after frame");
        impl->cineHintUntil = (float)glfwGetTime() + 4.0f;
    }
    impl->ePrev = eDown;
    // S-4 tour v2 (T): recorrido guiado por capas con camara propia por parada.
    // Click fuera de la UI aborta (la camara se queda donde esta).
    bool tDown = glfwGetKey(window, GLFW_KEY_T) == GLFW_PRESS;
    if (tDown && !impl->tPrev) {
        impl->tourOn = !impl->tourOn;
        if (impl->tourOn) {
            impl->tourT = 0.0f;
            impl->tourStop = -1;
            impl->tourPaused = false;
            // Punto de partida limpio: TODO apagado antes de la primera parada.
            applySettingsLines(tour::splitLines(tour::initialReset()));
            syncLayerFlags();
            snprintf(impl->hintMsg, sizeof(impl->hintMsg),
                     "TOUR ON - T/click exit, Space pause, arrows prev/next");
            impl->cineHintUntil = (float)glfwGetTime() + 4.0f;
        }
    }
    impl->tPrev = tDown;
    if (impl->tourOn) {
        ImGuiIO& ioT = ImGui::GetIO();
        const bool clickAbort =
            ((glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS) ||
             (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS) ||
             (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_MIDDLE) == GLFW_PRESS)) &&
            !ioT.WantCaptureMouse;
        if (clickAbort) {
            impl->tourOn = false;
            snprintf(impl->hintMsg, sizeof(impl->hintMsg), "TOUR OFF - camera is yours");
            impl->cineHintUntil = (float)glfwGetTime() + 4.0f;
        } else {
            // Pausa (Espacio) y salto entre paradas (flechas).
            const bool spaceDown = glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS;
            if (spaceDown && !impl->tourSpacePrev) impl->tourPaused = !impl->tourPaused;
            impl->tourSpacePrev = spaceDown;

            const tour::State cur = tour::eval(impl->tourT);
            float acc = 0.0f;
            for (int i = 0; i < cur.index; ++i) acc += tour::stop(i).dur;
            const bool leftDown = glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS;
            const bool rightDown = glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS;
            if (rightDown && !impl->tourRightPrev && cur.index + 1 < tour::count())
                impl->tourT = acc + tour::stop(cur.index).dur + 0.001f;
            else if (leftDown && !impl->tourLeftPrev && cur.index > 0)
                impl->tourT = acc - 0.001f;
            impl->tourLeftPrev = leftDown;
            impl->tourRightPrev = rightDown;

            if (!impl->tourPaused) impl->tourT += deltaTime;
            const tour::State st = tour::eval(impl->tourT);
            if (st.index != impl->tourStop) {
                // Entrada en parada: aplicar capas/modo una sola vez.
                impl->tourStop = st.index;
                impl->tourCaptured = false;
                const tour::Stop& s = tour::stop(st.index);
                const std::vector<std::string> lines = tour::splitLines(s.apply);
                if (!lines.empty()) {
                    applySettingsLines(lines);
                    // Los flags cambian fuera de la UI: propagarlos a las
                    // capas (la UI solo llama a los setters al hacer click).
                    syncLayerFlags();
                }
                if (s.replay) impl->replayMode = true;
            }
            const tour::Stop& cs = tour::stop(st.index);
            impl->camera.rotateX = st.rx;
            // Las paradas con `spin` giran el globo mientras se muestra la capa.
            impl->camera.rotateY = st.ry + (cs.spin ? 0.6f * st.localT : 0.0f);
            impl->camera.distance = st.dist;
            // Animacion declarada de explode (solo paradas que la piden):
            // demuestra que la vista es exploded sin cambiar el estado final.
            if (cs.explodeMode != 0) {
                const float u = (cs.dur > 0.0f) ? (st.localT / cs.dur) : 1.0f;
                float e = 1.0f;
                if (cs.explodeMode == 1) {
                    e = 1.0f + 4.0f * u;   // rampa 1 -> 5
                } else {
                    // oscila 5-1-5-1-5 y acaba en 5 (u=1 -> sin=0)
                    e = 5.0f - 4.0f * std::fabs(std::sin(u * 3.14159265f * 2.0f));
                }
                impl->explodeFactor = e;
                impl->volumeLayer.setExplode(e);
                impl->refShells.setExplode(e);
            }
            // HF en el tour: primero toda la ruta con un color cambiante, luego
            // cada tramo con su propio color cambiante (fase 1 / fase 2).
            if (std::string(cs.id) == "hf") {
                impl->hfTrace.setTourPhase(st.localT < cs.dur * 0.5f ? 1.0f : 2.0f);
            } else {
                impl->hfTrace.setTourPhase(0.0f);
            }

            // Captura de evidencia al final de la parada (pose alcanzada).
            if (cs.capture && !impl->tourCaptured && st.localT >= cs.dur - 0.2f) {
                impl->tourCaptured = true;
                impl->captureRequested = true;
                impl->captureName = std::string("tour_") +
                    (st.index < 9 ? "0" : "") + std::to_string(st.index + 1) + "_" + cs.id + ".png";
            }
            if (st.done) {
                impl->tourOn = false;
                snprintf(impl->hintMsg, sizeof(impl->hintMsg), "TOUR COMPLETE - camera is yours");
                impl->cineHintUntil = (float)glfwGetTime() + 4.0f;
            }
        }
    }
    if (impl->cineMode) {
        impl->camera.rotateY += deltaTime * impl->cineSpeed;
    }

    // Mouse orbit
    double xpos, ypos;
    glfwGetCursorPos(window, &xpos, &ypos);

    // No orbitar el globo cuando el ratón está sobre la interfaz (sliders, checkboxes),
    // para que arrastrar un slider no gire la cámara.
    ImGuiIO& io = ImGui::GetIO();
    if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS && !io.WantCaptureMouse) {
        float dx = (float)(xpos - lastMouseX);
        float dy = (float)(ypos - lastMouseY);
        // Este-oeste invertido (pedido del usuario): arrastrar a la derecha
        // gira el globo a la izquierda, como "agarrandolo". Norte-sur igual.
        impl->camera.rotateY -= dx * 0.005f;
        impl->camera.rotateX += dy * 0.005f;
        impl->camera.rotateX = glm::clamp(impl->camera.rotateX, -1.5f, 1.5f);
    }

    lastMouseX = (float)xpos;
    lastMouseY = (float)ypos;

    // Zoom por rueda: solo cuando el cursor NO esta sobre la UI (si esta sobre
    // un slider, la rueda lo ajusta a el; el callback de scroll lo respeta).
    // (El callback real se instala una vez en init; aqui no se toca.)
    // Simple zoom with keys
    if (glfwGetKey(window, GLFW_KEY_EQUAL) == GLFW_PRESS ||
        glfwGetKey(window, GLFW_KEY_KP_ADD) == GLFW_PRESS)
        impl->camera.distance -= 0.02f;
    if (glfwGetKey(window, GLFW_KEY_MINUS) == GLFW_PRESS ||
        glfwGetKey(window, GLFW_KEY_KP_SUBTRACT) == GLFW_PRESS)
        impl->camera.distance += 0.02f;

    // Lote 5E: el limite sube de 20 a 45 R_E para que quepa el rio de viento
    // solar (18-28 R_E). La magnetopausa sigue igual; solo cambia el zoom maximo.
    impl->camera.distance = glm::clamp(impl->camera.distance, 1.5f,
                                       impl->heliosphereView ? 200.0f : 45.0f);
}

// DW.56-S4: grid operativo = IDW de residuo para foF2/hmF2; las demas
// variables siguen con el interpolador historico.
GridData s4OperativeGrid(const std::vector<StationSample>& samples, int var,
                                int w, int h, double epoch, float f107) {
    if (var == 0 || var == 2)
        return idwres::giroResidualGridVar(samples, epoch, f107, w, h, var);
    return giroInterpGrid(samples, var, w, h);
}

void App::update(float dt) {
    // Catalogo GIRO listo (hilo background) -> aplicar puntos y arrancar datos.
    if (impl->catalogReady.load() && !impl->catalogApplied) {
        impl->ionosondeLayer.updateSamples(giroPointsFrom(impl->giro.getSamples()));
        impl->lowerLayers.updateEs(giroPointsFrom(impl->giro.getSamples()));
        impl->giro.fetchStationsAsync();
        impl->catalogApplied = true;
    }

    // P0-5(b): autosave movido aqui (hilo principal) desde fetchWorker.
    // serializeSettings() lee ~100 campos GUI que muta este mismo hilo: la
    // serializacion solo es segura aqui. saveSettings usa escritura atomica
    // (tmp+rename), y el save al salir sigue en shutdown(). Como mucho una
    // comprobacion cada 10 s.
    {
        static double lastSettingsCheck = 0.0;
        const double nowS = glfwGetTime();
        if (nowS - lastSettingsCheck >= 10.0) {
            lastSettingsCheck = nowS;
            if (serializeSettings() != impl->lastSavedSettings) saveSettings();
        }
    }

    // Consumir bundles del hilo worker (red+parse fuera del hilo de render).
    consumeBundles();

    // GIRO: refresco periodico de las estaciones en background (5 min; M4:
    // el adapter filtra por estacion con cache 10 min/backoff y solo hace
    // polling a las prioritarias). Ebro directo: idem. DIAS complemento: idem.
    // La red NOAA la hace el worker.
    static double lastIndexFetch = -1.0;
    double now = glfwGetTime();
    // DW.22: reseteo de historia por dato real, salto de replay o camara.
    if (impl->temporalAccum) {
        double agg = 0.0;
        {
            std::lock_guard<std::mutex> lk(impl->bundleMutex);
            for (const auto& st : impl->provBoard) {
                if (st.id == provstatus::PROV_TEC ||
                    st.id == provstatus::PROV_GIRO ||
                    st.id == provstatus::PROV_WIND)
                    agg = std::max(agg, st.dataEpoch);
            }
        }
        bool rst = false;
        if (agg > 0.0) {
            if (impl->temporalLastAgg > 0.0 && agg - impl->temporalLastAgg > 600.0)
                rst = true;
            impl->temporalLastAgg = agg;
        }
        static double lastRep = -1.0;
        if (impl->replayMode) {
            if (lastRep >= 0.0 && std::fabs(impl->replayEpoch - lastRep) > 30.0)
                rst = true;
            lastRep = impl->replayEpoch;
        } else {
            lastRep = -1.0;
        }
        static float lastRX = 1e9f, lastRY = 1e9f, lastDist = 1e9f;
        if (lastRX < 1e8f &&
            (std::fabs(impl->camera.rotateX - lastRX) > 0.02f ||
             std::fabs(impl->camera.rotateY - lastRY) > 0.02f ||
             std::fabs(impl->camera.distance - lastDist) > 0.05f))
            rst = true;
        lastRX = impl->camera.rotateX;
        lastRY = impl->camera.rotateY;
        lastDist = impl->camera.distance;
        if (rst) { ++impl->temporalResets; impl->temporalClear = true; }
    }
    if (lastIndexFetch < 0 || (now - lastIndexFetch) > 300.0) {
        if (impl->catalogApplied && !impl->giro.isFetching()) {
            impl->giro.fetchStationsAsync();
        }
        impl->ebro.fetchAsync((double)std::time(nullptr));
        if (!impl->dias.isFetching()) {
            impl->dias.fetchAsync((double)std::time(nullptr));
        }
        lastIndexFetch = now;
    }

    // ---- M4R-A (FASE A sellada): failover kc2g — lgdc primario escalonado,
    // kc2g entra SOLO cuando lgdc falla (conmutacion automatica en ambos
    // sentidos; always-on moveria el riesgo de baneo al redistribuidor
    // voluntario — fuera por sello). Evidencia NEGATIVA de fallo de lgdc:
    // ronda con >=3 intentos y 0 aciertos (429 duro en curso) o catalogo
    // caido (sin estaciones: sin ronda posible). Evidencia POSITIVA de
    // recuperacion: aciertos en la ronda Y datos. Histeresis anti-flap:
    // una vez en fallback se sale SOLO con evidencia positiva — la
    // ventana breve de ronda recien reseteada (attempted<3) no cuenta
    // como recuperacion. La ronda escalonada sigue su curso en
    // background — primaria sigue siendo primaria. Si kc2g tambien cae
    // (>30 min sin batch bueno), la red final es el modelo (M5). ----
    const bool kc2gMode = [&]() -> bool {
        GiroAdapter::GiroNetStatus gsF = impl->giro.getNetStatus();
        const bool catalogFailed = impl->catalogDone.load() && !impl->catalogReady.load();
        const bool failing = (gsF.roundAttempts >= 3 && gsF.roundOk == 0) || catalogFailed;
        const bool recovering = (gsF.roundOk > 0 && gsF.withData > 0);
        const int prevMode = impl->ionSourceMode.load();
        const bool wantFailover = failing ||
            (prevMode == Impl::SRC_KC2G_FALLBACK && !recovering);
        const double wallNow = (double)std::time(nullptr);
        Kc2gAdapter::Kc2gStatus ks = impl->kc2g.getStatus();
        const bool kc2gActive = ks.panelUsable > 0 && ks.lastOkUtc > 0.0 &&
                                (wallNow - ks.lastOkUtc) <= 1800.0;
        int mode = Impl::SRC_MODEL;
        if (wantFailover && kc2gActive) mode = Impl::SRC_KC2G_FALLBACK;
        else if (gsF.withData > 0 && !failing) mode = Impl::SRC_GIRO_LIVE;
        impl->ionSourceMode.store(mode);
        // Fetch del failover: 1 GET por ciclo (600 s, el ritmo GIRO) SOLO
        // mientras se quiera failover — nunca en GIRO-live estable.
        if (wantFailover && !impl->kc2g.isFetching() &&
            (ks.lastFetchUtc <= 0.0 || wallNow - ks.lastFetchUtc >= 600.0)) {
            impl->kc2g.fetchAsync(wallNow);
        }
        // Fusion cacheada del modo fallback (antes de replay/gsLive).
        if (mode == Impl::SRC_KC2G_FALLBACK && ks.lastOkUtc != impl->kc2gMergedStamp) {
            impl->kc2gMerged = mergeKc2g(impl->giro.getSamples(), impl->kc2g.copySamples());
            impl->kc2gMergedStamp = ks.lastOkUtc;
        }
        return mode == Impl::SRC_KC2G_FALLBACK;
    }();

    // Replay temporal: TEC interpolado + red GIRO muestreada al mismo instante.
    // En replay, puntos, grids derivados (foF2/MUF/hmF2/NmF2/LUF/FOT/Spread-F)
    // y panel de estacion siguen al tiempo de replay, no al directo.
    // M-irtam-replay-A (ruling R1 Q5): el cursor primario es el EPOCH
    // continuo sobre la ventana de union (168 h); replayPos se DERIVA del
    // epoch para el lerp TEC interno (inversion mecanica del bloque previo).
    double replayEpoch = -1.0;
    static bool kc2gReplayLogged = false;  // FASE B (P3): log una vez por entrada
    {
        // Copia minima bajo lock (el hilo de precarga puede estar escribiendo).
        GridData fa, fb;
        double f = 0.0;
        bool havePair = false;
        if (impl->replayMode) {
            const double nowUtc = (double)std::time(nullptr);
            const double winStart =
                nowUtc - irtamstate::kIrtamReplayWindowSec;
            // M-irtam-replay-031 (toggle): un solo camino con bounds; en modo
            // por capa los bounds son el rango con dato de la activa, con
            // fallback declarado a la union (jamas cursor congelado).
            double loBound = winStart;
            double hiBound = nowUtc;
            if (impl->replayLayerLoop) {
                irtamstate::LayerRanges lr;
                {
                    std::lock_guard<std::mutex> tlk(impl->tecHistMutex);
                    if (impl->tecHist.size() >= 2) {
                        lr.tecOldest = impl->tecHist.front().timestamp;
                        lr.tecNewest = impl->tecHist.back().timestamp;
                    }
                }
                const double hh = impl->giro.getNetStatus().histHours;
                if (hh > 0.0) {
                    lr.giroNewest = nowUtc;
                    lr.giroOldest = nowUtc - hh * 3600.0;
                }
                const irtamstate::LayerLoopRange llr =
                    irtamstate::layerLoopRange(impl->mapVariable, nowUtc, lr);
                if (llr.valid) {
                    loBound = llr.oldest;
                    hiBound = llr.newest;
                }
            }
            if (impl->replayPlaying) {
                if (impl->replayEpoch <= 0.0) impl->replayEpoch = loBound;
                // 1x = 1 frame TEC equiv/s (1200 s); loop en [loBound,hiBound]:
                // union 168 h por defecto, rango con dato en modo por capa.
                // M-irtam-replay-024 (ruling R2 PERF): dt acotado a <=100 ms
                // SOLO para este avance (rompe la amplificacion miss->dt
                // gigante->salto multi-slot->miss); el dt global intacto.
                const double advDt = dt > 0.1 ? 0.1 : (double)dt;
                const double step = advDt * impl->replaySpeed * 1200.0;
                const double prevEpoch = impl->replayEpoch;
                // DW.14: en modo por capa TEC, saltar los huecos sin datos en
                // vez de reproducir vacio. No fabrica frames ni toca
                // timestamps; solo mueve el cursor al inicio del cluster
                // siguiente cuando el hueco supera kLoopGapJoinSec.
                if (impl->replayLayerLoop && impl->mapVariable == 0) {
                    std::vector<double> epochs;
                    {
                        std::lock_guard<std::mutex> tlk(impl->tecHistMutex);
                        epochs.reserve(impl->tecHist.size());
                        for (const auto& g : impl->tecHist)
                            epochs.push_back(g.timestamp);
                    }
                    const std::vector<irtamstate::LoopCluster> cl =
                        irtamstate::loopClusters(epochs,
                                                 irtamstate::kLoopGapJoinSec);
                    impl->replayLoopClusters = (int)cl.size();
                    double skipped = 0.0;
                    impl->replayEpoch = irtamstate::advanceLoopEpoch(
                        prevEpoch, step, cl, loBound, hiBound,
                        irtamstate::kLoopGapJoinSec, &skipped);
                    if (skipped > 0.0) {
                        ++impl->replayLoopJumps;
                        impl->replayLoopSkippedSec += skipped;
                        std::fprintf(
                            stderr,
                            "[Replay] skip hueco %.1f h (%.0f s) clusters=%d\n",
                            skipped / 3600.0, skipped, (int)cl.size());
                    }
                    if (!irtamstate::insideLoopData(
                            impl->replayEpoch, cl,
                            irtamstate::kLoopGapJoinSec)) {
                        ++impl->replayLoopIntervalsNoData;
                    }
                } else {
                    impl->replayEpoch += step;
                    if (impl->replayEpoch > hiBound) impl->replayEpoch = loBound;
                }
                // Cierre de loop: contadores del slice y reinicio.
                if (impl->replayEpoch == loBound && prevEpoch != loBound) {
                    std::fprintf(
                        stderr,
                        "[Replay] loop stats clusters=%d jumps=%d "
                        "skippedSec=%.0f intervalsNoData=%lld speed=%.1f\n",
                        impl->replayLoopClusters, impl->replayLoopJumps,
                        impl->replayLoopSkippedSec,
                        (long long)impl->replayLoopIntervalsNoData,
                        (double)impl->replaySpeed);
                    impl->replayLoopJumps = 0;
                    impl->replayLoopSkippedSec = 0.0;
                    impl->replayLoopIntervalsNoData = 0;
                }
            }
            if (impl->replayEpoch <= 0.0) impl->replayEpoch = loBound;
            if (impl->replayEpoch < loBound) impl->replayEpoch = loBound;
            if (impl->replayEpoch > hiBound) impl->replayEpoch = hiBound;
            replayEpoch = impl->replayEpoch;
            std::lock_guard<std::mutex> lk(impl->tecHistMutex);
            if (impl->tecHist.size() >= 2) {
                double pos = 0.0;
                if (replayEpoch <= impl->tecHist.front().timestamp) {
                    pos = 0.0;
                } else if (replayEpoch >= impl->tecHist.back().timestamp) {
                    pos = (double)impl->tecHist.size() - 1.0;
                } else {
                    for (size_t k = 0; k + 1 < impl->tecHist.size(); k++) {
                        const double t0 = impl->tecHist[k].timestamp;
                        const double t1 = impl->tecHist[k + 1].timestamp;
                        if (replayEpoch >= t0 && replayEpoch <= t1) {
                            pos = (double)k +
                                  (t1 > t0 ? (replayEpoch - t0) / (t1 - t0)
                                           : 0.0);
                            break;
                        }
                    }
                }
                impl->replayPos = pos;
                size_t i0 = (size_t)pos;
                if (i0 >= impl->tecHist.size() - 1) i0 = impl->tecHist.size() - 2;
                f = pos - (double)i0;
                fa = impl->tecHist[i0];
                fb = impl->tecHist[i0 + 1];
                havePair = true;
            }
        } else {
            impl->giroReplayCache.clear();
        }
        if (havePair) {
            if (impl->mapVariable == 0) {
                updateMainGrid(blendGrids(fa, fb, f));
            }
            replayEpoch = fa.timestamp * (1.0 - f) + fb.timestamp * f;
            // FASE B (P3): en fallback se fusionan HISTORIAS muestreadas al
            // replayEpoch (GIRO pre-caida + kc2g acumulada P1). Fuera del
            // rango acumulado el clamp es freeze honesto (una linea de log).
            if (kc2gMode) {
                impl->giroReplayCache = mergeKc2g(impl->giro.sampleHistoryAt(replayEpoch),
                                                  impl->kc2g.sampleHistoryAt(replayEpoch));
                if (!kc2gReplayLogged) {
                    kc2gReplayLogged = true;
                    int nSt = 0;
                    double t0 = 0.0, t1 = 0.0;
                    if (impl->kc2g.historyStats(nSt, t0, t1) && nSt > 0) {
                        char c0[16] = "--:--", c1[16] = "--:--";
                        { std::time_t tt = (std::time_t)t0; std::tm gg;
#ifdef _WIN32
                          gmtime_s(&gg, &tt);
#else
                          gmtime_r(&tt, &gg);
#endif
                          strftime(c0, sizeof(c0), "%H:%M", &gg); }
                        { std::time_t tt = (std::time_t)t1; std::tm gg;
#ifdef _WIN32
                          gmtime_s(&gg, &tt);
#else
                          gmtime_r(&tt, &gg);
#endif
                          strftime(c1, sizeof(c1), "%H:%M", &gg); }
                        printf("[kc2g] replay: %d st with history, range [%s..%s UTC]\n",
                               nSt, c0, c1);
                    } else {
                        printf("[kc2g] replay: sin historia acumulada (freeze honesto FASE A)\n");
                    }
                }
            } else {
                impl->giroReplayCache = impl->giro.sampleHistoryAt(replayEpoch);
                kc2gReplayLogged = false;
            }
        } else {
            kc2gReplayLogged = false;
        }
    }

    // M2: el sol sigue al dato - epoch efectivo = replay si hay par, wall-clock
    // si no. Snap puro al conmutar live<->replay: el dato salta en ese mismo
    // frame y un ease dejaria el terminador incoherente con el grid durante la
    // transicion (enmienda MUSE al sello del scope: coherencia > suavidad).
    // El wrap del loop de replay tambien hace snap (el dato salta ahi igual).
    // M-irtam-replay-027 (opcion A del veredicto 026): el sol sigue al CURSOR
    // (impl->replayEpoch), no al local TEC-clamped — si no, queda clavado en
    // T-24h el 86% del bucle de 168 h. En live, wall-clock como siempre.
    double effEpoch = (impl->replayMode && impl->replayEpoch > 0.0)
                          ? impl->replayEpoch
                          : (double)std::time(nullptr);
    impl->updateSunDirection(effEpoch);
    impl->terminator.update(impl->sunDirection);  // anillo dia/noche real (~1 KB/frame)

    // M4R-A: fuente viva por modo (kc2g-fallback -> fusion cacheada).
    const std::vector<StationSample>& gsLive =
        kc2gMode ? impl->kc2gMerged : impl->giro.getSamples();
    const std::vector<StationSample>& gsAct =
        (impl->replayMode && !impl->giroReplayCache.empty()) ? impl->giroReplayCache : gsLive;

    // Reflejar en la capa de ionosondas el estado de las muestras GIRO (streaming
    // incremental: el hilo background va completando estaciones poco a poco).
    // En replay se muestran las muestras interpoladas al tiempo de replay.
    // En live se fusiona DIAS (rellena huecos GIRO con coords del catalogo).
    impl->ionosondeLayer.setFetching(impl->giro.isFetching() && !impl->replayMode);
    impl->ionosondeLayer.setProgress(impl->giro.getProgress());
    impl->ionosondeLayer.setDataIndicator(
        kc2gMode ? impl->kc2g.getDataIndicator() : impl->giro.getDataIndicator());
    static double lastSamplesApply = -1.0;
    if (lastSamplesApply < 0 || (now - lastSamplesApply) > 2.0) {
        if (impl->replayMode) {
            impl->ionosondeLayer.updateSamples(giroPointsFrom(gsAct));
            impl->lowerLayers.updateEs(giroPointsFrom(gsAct));
        } else {
            const auto merged = giroPointsFrom(mergeDias(gsLive, impl->dias.copySamples()));
            impl->ionosondeLayer.updateSamples(merged);
            impl->lowerLayers.updateEs(merged);
        }
        lastSamplesApply = now;
    }

    // Si la variable de mapa es una magnitud GIRO (1-4), re-agregar su grid interpolado
    // cuando las muestras gyro hayan cambiado (streaming incremental).
    // Fase 5: variables 5-7 (LUF/FOT/Spread-F) via RadioPropagationAdapter.
    // En replay, los grids derivados tambien siguen al tiempo de replay (gsAct).
    // M-irtam-replay-024 (ruling R2 PERF): el render NUNCA muestrea en
    // caliente — consumeIrtamBracket postea al worker y pinta lo listo.
    if (impl->mapVariable >= 1 && impl->mapVariable <= 4) {
        bool centered = (impl->mapVariable == 3);  // hmF2: relieve de alturas reales
        impl->tecLayer.setDisplaceCentered(centered);
        impl->shellLayer.setDisplaceCentered(centered);
        const double s4ep = (impl->replayMode && impl->replayEpoch > 0.0)
            ? impl->replayEpoch : (double)std::time(nullptr);
        float s4f = 120.0f;
        auto s4idx = impl->getIndices();
        if (s4idx) s4f = (double)s4idx->snap.f107;
        updateMainGrid(s4OperativeGrid(gsAct, impl->mapVariable - 1, 72, 72, s4ep, s4f));
    } else if (impl->mapVariable >= 5 && impl->mapVariable <= 7) {
        float kpProxy = currentKp();
        double epoch = (impl->replayMode && impl->replayEpoch > 0.0) ? impl->replayEpoch
                       : (replayEpoch > 0.0)                         ? replayEpoch
                                                                     : (double)std::time(nullptr);
        // M7 (plan 10): flujo X-ray del ultimo bundle para el termino SID
        // del LUF en la rejilla (mismo guard que el flare del volumen).
        float xrFlux = (impl->lastXray && impl->lastXray->latest.valid)
            ? impl->lastXray->latest.flux : 0.0f;
        updateMainGrid(radioInterpGrid(gsAct,
            impl->mapVariable - 5, 72, 72, epoch, kpProxy, xrFlux));
    } else if (impl->mapVariable == 8 || impl->mapVariable == 9) {
        // M-IRTAM-F2 (P4, F2-R2): streaming honesto — sin valid no se dibuja.
        // M-irtam-replay-A + TEC-ext 034: ventana de union (168 h) =
        // [T-168,T-72] solo-IRTAM (muestreo lerp al epoch) · [T-72,T]
        // solo-TEC (TEC-ext 034: ventana 72 h con backfill de precarga) ·
        // solape TEC-IRTAM = borde T-72. En live: bundle fresco.
        // En replay: ultima muestra lista del worker (024: jamas en caliente).
        // M-irtam-replay-028: lerp por cursor sobre el bracket (simetria TEC).
        if (impl->replayMode) {
            IrtamBracketView v;
            if (consumeIrtamBracket(0, v)) {
                const std::vector<float>& v0 =
                    (impl->mapVariable == 8) ? v.a0 : v.b0;
                const std::vector<float>& v1 =
                    (impl->mapVariable == 8) ? v.a1 : v.b1;
                GridData g = lerpBracketGrid(v0, v1, v.t0, v.t1,
                                             impl->replayEpoch);
                if (g.valid) updateMainGrid(g);
            }
        } else {
            auto ib = impl->getIrtam();
            if (ib && ib->valid)
                updateMainGrid(impl->mapVariable == 8 ? ib->foF2 : ib->hmF2);
        }
    } else if (impl->mapVariable == 10 || impl->mapVariable == 11) {
        // F2-B0B1-R1 Q3: streaming B0/B1 (misma honestidad; par ausente =
        // ausente). B0 con clamp-color via copia display-only.
        // M-irtam-replay-A: en replay, muestra al epoch (mismo cache P7).
        // D2 (veredicto 018): else espejo de 8/9 — sin el, el bundle fresco
        // pisaria la muestra cada frame.
        // M-irtam-replay-024: consume del worker (jamas en caliente).
        // M-irtam-replay-028: lerp por cursor sobre el bracket (simetria TEC).
        if (impl->replayMode) {
            IrtamBracketView v;
            if (consumeIrtamBracket(1, v)) {
                const std::vector<float>& v0 =
                    (impl->mapVariable == 10) ? v.a0 : v.b0;
                const std::vector<float>& v1 =
                    (impl->mapVariable == 10) ? v.a1 : v.b1;
                GridData g = lerpBracketGrid(v0, v1, v.t0, v.t1,
                                             impl->replayEpoch);
                if (g.valid) {
                    if (impl->mapVariable == 10) {
                        for (float& vv : g.values)
                            if (vv < 0.0f) vv = 0.0f;
                    }
                    updateMainGrid(g);
                }
            }
        } else {
            auto ib = impl->getIrtam();
            if (ib && ib->valid) {
                const GridData& src =
                    (impl->mapVariable == 10) ? ib->b0 : ib->b1;
                if (!src.values.empty() && src.valid) {
                    if (impl->mapVariable == 10) {
                        GridData g = src;
                        for (float& v : g.values)
                            if (v < 0.0f) v = 0.0f;
                        updateMainGrid(g);
                    } else {
                        updateMainGrid(src);
                    }
                }
            }
        }
    }

    // M8 (plan 11.5): grids del circuito HF cacheados en impl + rebuild del
    // circuito SOLO cuando cambia el input (P7): cadencia 1 s en live (los
    // datos GIRO mudan cada ~300 s), salto de epoch > 30 s (scrub de replay
    // reactivo - el trazado y la matriz siguen al scrub, aceptacion 4) o
    // dirty del panel (freq/TX/RX). Apagado por defecto: coste cero salvo
    // capa visible o panel abierto.
    // M8fix-2 (re-captura del bucket): el checkbox/persist gobiernan
    // hfTraceVisible, pero visible_ nace false y nadie llamaba setVisible
    // — render() early-returnaba siempre (HFTraceLayer.cpp) => ribbon
    // indibujable. Sync por frame antes del gate: arranque (settings.cfg),
    // toggle y cierre de panel cubiertos sin invarianza de escritores.
    impl->hfTrace.setVisible(impl->hfTraceVisible);
    if (impl->hfTraceVisible || impl->hfPanelOpen) {
        static double lastHfGrid = -1.0;
        static double lastHfEpoch = -1.0;
        const double hfEpoch = (impl->replayMode && impl->replayEpoch > 0.0) ? impl->replayEpoch
                               : (replayEpoch > 0.0)                         ? replayEpoch
                                                                             : (double)std::time(nullptr);
        const bool hfEpochJump = (lastHfEpoch < 0.0) || std::fabs(hfEpoch - lastHfEpoch) > 30.0;
        // DW.15 v3: estado del circuito contra el rango de la FUENTE ACTIVA
        // (kc2g en failover, GIRO en modo normal). El gap se calcula aqui
        // porque layerDataTime da gapSec=0 antes del borde.
        {
            const double hfNow = (double)std::time(nullptr);
            double hfOldest = -1.0, hfNewest = -1.0;
            if (kc2gMode) {
                int nSt = 0;
                double t0 = 0.0, t1 = 0.0;
                if (impl->kc2g.historyStats(nSt, t0, t1) && nSt > 0 && t1 > t0) {
                    hfOldest = t0;
                    hfNewest = t1;   // historyStats: t0=min, t1=max
                } else {
                    // Fallback: min/max real de la fuente mergeada.
                    for (const auto& hs : impl->giroReplayCache) {
                        if (hs.timeUtc <= 0.0) continue;
                        if (hfOldest < 0.0 || hs.timeUtc < hfOldest)
                            hfOldest = hs.timeUtc;
                        if (hs.timeUtc > hfNewest) hfNewest = hs.timeUtc;
                    }
                }
                impl->hfCircuitSource = "kc2g";
            } else {
                const GiroAdapter::GiroNetStatus hfGs = impl->giro.getNetStatus();
                if (hfGs.histHours > 0.0) {
                    hfNewest = hfNow;
                    hfOldest = hfNow - hfGs.histHours * 3600.0;
                }
                impl->hfCircuitSource = "GIRO";
            }
            // Nota de formato: en kc2g NO usar histHours (puede ser 0);
            // la amplitud mostrada es la del rango activo (t1-t0)/3600.
            impl->hfCircuitHistSpan =
                (hfOldest > 0.0 && hfNewest > hfOldest)
                    ? (hfNewest - hfOldest) / 3600.0 : 0.0;
            impl->hfCircuitFresh = irtamstate::circuitHasFreshDataInRange(
                hfEpoch, hfOldest, hfNewest, impl->irtamSampleBusy.load());
            impl->hfCircuitGapSec = 0.0;
            if (hfOldest > 0.0 && hfEpoch < hfOldest)
                impl->hfCircuitGapSec = hfOldest - hfEpoch;
            else if (hfNewest > 0.0 && hfEpoch > hfNewest)
                impl->hfCircuitGapSec = hfEpoch - hfNewest;
        }
        if (lastHfGrid < 0.0 || (now - lastHfGrid) > 1.0 || hfEpochJump || impl->hfCircuitDirty) {
            lastHfGrid = now;
            lastHfEpoch = hfEpoch;
            impl->hfCircuitDirty = false;
            float hfKp = currentKp();
            float hfFlux = (impl->lastXray && impl->lastXray->latest.valid)
                ? impl->lastXray->latest.flux : 0.0f;
            const double s4ep = (impl->replayMode && impl->replayEpoch > 0.0)
                ? impl->replayEpoch : (double)hfEpoch;
            float s4f = 120.0f;
            auto s4idx = impl->getIndices();
            if (s4idx) s4f = (double)s4idx->snap.f107;
            impl->hfFoF2Grid = s4OperativeGrid(gsAct, 0, 72, 72, s4ep, s4f);  // foF2
            impl->hfHmF2Grid = s4OperativeGrid(gsAct, 2, 72, 72, s4ep, s4f);  // hmF2
            impl->hfLufGrid  = radioInterpGrid(gsAct, 0, 72, 72, hfEpoch, hfKp, hfFlux);  // LUF M7
            impl->hfEs = hfp533::foEsFbEs(gsAct);
            impl->hfGridStamp++;
            // Resolver TX/RX por codigo sobre gsAct (coords del catalogo):
            // TX = override del dropdown o estacion pineada o DB049 (default
            // demo); RX = override (dropdown/pick) o EG931 (plan 11.4, P0).
            HFTraceLayer::Input hfIn;
            // DW.16: ruta gris sin dato. Durante el tour se muestran los
            // colores calculados (MODELO rotulado en el panel), a peticion
            // del usuario: el tour es una demo, no una medida.
            hfIn.noData = !impl->hfCircuitFresh && !impl->tourOn;
            std::string hfWantTx = impl->hfTxCode;
            if (hfWantTx.empty()) hfWantTx = impl->pinnedCode;
            if (hfWantTx.empty()) hfWantTx = "DB049";
            const std::string hfWantRx = impl->hfRxCode.empty() ? std::string("EG931") : impl->hfRxCode;
            for (const auto& hs : gsAct) {
                if (!hfIn.txValid && hs.code == hfWantTx && (hs.latDeg != 0.0f || hs.lonDeg != 0.0f)) {
                    hfIn.txValid = true;
                    hfIn.txLatDeg = (double)hs.latDeg;
                    hfIn.txLonDeg = (double)hs.lonDeg;
                }
                if (!hfIn.rxValid && hs.code == hfWantRx && (hs.latDeg != 0.0f || hs.lonDeg != 0.0f)) {
                    hfIn.rxValid = true;
                    hfIn.rxLatDeg = (double)hs.latDeg;
                    hfIn.rxLonDeg = (double)hs.lonDeg;
                }
            }
            hfIn.freqMHz = impl->hfFreqMHz;
            hfIn.heightExag = impl->explodeFactor;   // M9: el arco acompana la altura visual (Ionosphere/Explode)
            hfIn.apexOffsetKm = impl->altKm - 300.0f;   // M9fix: apice = (h' + altKm-300)·exag — sigue al slider de capa (default 300 = M9 byte-exacto)
            hfIn.gridStamp = impl->hfGridStamp;
            // M-12b: relleno declarado para huecos de rejilla (oceano/sin
            // estaciones): mediana global de las muestras del cursor.
            {
                std::vector<float> vf, vh;
                for (const auto& hs : gsAct) {
                    if (!hs.valid) continue;
                    if (hs.foF2 > 0.0f) vf.push_back(hs.foF2);
                    if (hs.hmF2 > 0.0f) vh.push_back(hs.hmF2);
                }
                if (!vf.empty()) hfIn.fallbackFoF2MHz = RadioPropagationAdapter::medianOf(vf);
                if (!vh.empty()) hfIn.fallbackHmF2Km = RadioPropagationAdapter::medianOf(vh);
            }
            if (impl->hfFoF2Grid.valid && !impl->hfFoF2Grid.values.empty())
                hfIn.foF2Grid = impl->hfFoF2Grid.values.data();
            if (impl->hfHmF2Grid.valid && !impl->hfHmF2Grid.values.empty())
                hfIn.hmF2Grid = impl->hfHmF2Grid.values.data();
            if (impl->hfLufGrid.valid && !impl->hfLufGrid.values.empty())
                hfIn.lufGrid = impl->hfLufGrid.values.data();
        hfIn.esPoints.clear();
        for (const auto& sp : gsAct) {
            if (!sp.valid || sp.stale || !(sp.foEs > 0.0f)) continue;
            hfIn.esPoints.push_back({(double)sp.latDeg, (double)sp.lonDeg,
                                     (double)sp.foEs, sp.code});
        }
        // DW.67-G1: estaciones con foEs (validas, no stale), sin grid.
        hfIn.esPoints.clear();
        for (const auto& sp : gsAct) {
            if (!sp.valid || sp.stale || !(sp.foEs > 0.0f)) continue;
            hfIn.esPoints.push_back({(double)sp.latDeg, (double)sp.lonDeg,
                                     (double)sp.foEs, sp.code});
        }
        hfIn.gridW = 72;
            hfIn.gridH = 72;
            impl->hfTrace.update(hfIn);
        }
    }

    // Volumen Ne(h) + RefShells dinamicos: reconstruir cada ~5 s con las
    // muestras activas (sigue live, replay, sol y flares).
    // Ruling 190 (b): guard de clave enumerada — con todos los inputs
    // estaticos (replay en pausa) se salta el rebuild entero (cero stalls).
    // DW.52-S10: el worker construye el volumen; aqui solo se pide y consume.
    static double lastVolBuild = -1.0;
    static VolumeBuildKey lastVolKey;
    if (now - lastVolBuild > 5.0) {
        lastVolBuild = now;
        glm::vec3 sd = glm::normalize(impl->sunDirection);
        double volEpoch = (replayEpoch > 0.0) ? replayEpoch : (double)std::time(nullptr);
        double f107 = 120.0;
        auto idxB = impl->getIndices();
        if (idxB) f107 = (double)idxB->snap.f107;
        float flare = 1.0f;
        if (impl->lastXray && impl->lastXray->latest.valid)
            flare = XrayAdapter::flareFactor(impl->lastXray->latest.flux);
        VolumeBuildKey key;
        key.volEpoch = volEpoch;
        key.sunX = sd.x; key.sunY = sd.y; key.sunZ = sd.z;
        key.f107 = f107;
        key.flare = flare;
        key.samplesFp = volumeSamplesFingerprint(gsAct);
        key.sourceBits = (kc2gMode ? 1u : 0u) | (impl->replayMode ? 2u : 0u) |
                         (!impl->giroReplayCache.empty() ? 4u : 0u);
        key.armed = true;
        if (!volumeShouldRebuild(key, lastVolKey)) {
            impl->watchVolMs = 0.0;   // skip: inputs estaticos (guard 190b)
        } else {
            lastVolKey = key;
            {
                std::lock_guard<std::mutex> lk(impl->volMutex);
                impl->volKey = key;
                impl->volSamples = gsAct;
                impl->volSun = sd;
                impl->volEpoch = volEpoch;
                impl->volF107 = f107;
                impl->volFlare = flare;
                impl->volPending = true;
            }
            impl->volCv.notify_one();
        }
    }
    std::shared_ptr<const VolumeBuild> volBuilt;
    {
        std::lock_guard<std::mutex> lk(impl->volMutex);
        volBuilt = impl->volPublished;
    }
    if (volBuilt && volBuilt.get() != impl->volConsumed) {
        const double tApply = glfwGetTime();
        impl->volConsumed = volBuilt.get();
        impl->volumeLayer.updateVolume(volBuilt->vol);
        impl->lastVolume = volBuilt->vol;
        if (impl->sliceOn) rebuildSlice(true);
        if (volBuilt->pk.logNe.valid)
            impl->peakShell.updateFromGrids(volBuilt->pk.logNe, volBuilt->pk.hmKm);
        impl->tecColShell.updateFromGrids(volBuilt->tecModel, volBuilt->flatH);
        std::vector<float> hv;
        for (const auto& sp : gsAct) if (sp.valid && sp.hmF2 > 0.0f) hv.push_back(sp.hmF2);
        if (!hv.empty()) {
            std::sort(hv.begin(), hv.end());
            float mh = hv[hv.size() / 2];
            if (mh > 650.0f)
                printf("[App] WARNING: median hmF2 %.0f km approaches volume ceiling (700 km)\n", mh);
            impl->refShells.updateAltitudes(110.0f, std::max(150.0f, 0.8f * mh), mh);
        }
        impl->watchVolMs = (glfwGetTime() - tApply) * 1000.0;
    }

    // DW.60-S8: UNA sola época efectiva para muestreo y edad. En replay
    // es replayEpoch; nunca se usa el reloj de pared para medir la edad.
    const double nowWall = (double)std::time(nullptr);
    const double windEpoch = (impl->replayMode && impl->replayEpoch > 0.0)
                                 ? impl->replayEpoch : nowWall;
    swdelay::DelayedWind dw;
    const bool hasWindHist = impl->lastWind && !impl->lastWind->fullHist.empty();
    if (hasWindHist)
        dw = swdelay::sampleAt(impl->lastWind->fullHist, windEpoch);
    // DW.63-C1: frescura de la FUENTE (ultima muestra L1), NO de la
    // muestra retardada por x/v. `now` es replayEpoch en replay (nunca
    // el reloj de pared) y reloj de pared en vivo. Sin historial -> NoData.
    // DW.64-R1: ultima muestra VALIDA con timeUtc <= nowForStatus (no la
    // ultima del array: en replay puede ser posterior al cursor). Vacio -> NoData.
    const double nowForStatus = (impl->replayMode && impl->replayEpoch > 0.0)
        ? impl->replayEpoch : nowWall;
    double sourceEpoch = 0.0;
    if (hasWindHist) {
        const auto& h = impl->lastWind->fullHist;
        for (std::size_t k = h.size(); k-- > 0;) {
            if (h[k].valid && std::isfinite(h[k].timeUtc) &&
                h[k].timeUtc <= nowForStatus) {
                sourceEpoch = h[k].timeUtc;
                break;
            }
        }
    }
    impl->windStateInfo = wind::windStatus(nowForStatus, sourceEpoch);
    {
        const int staleMin = (int)(impl->windStateInfo.ageSec / 60.0);
        const bool isStale = impl->windStateInfo.status == wind::Status::Stale;
        if (isStale && staleMin != impl->windLoggedStaleMin) {
            impl->windLoggedStaleMin = staleMin;
            std::fprintf(stderr, "[Wind] stale +%d min (epoch %.0f)\n",
                         staleMin, windEpoch);
        } else if (!isStale) {
            impl->windLoggedStaleMin = -1;
        }
    }
    static int lastDelayMin = -1;
    static double lastDelayPrint = -1.0;
    if (dw.available) {
        const int dm = (int)(dw.travelSec / 60.0);
        // Throttle: la velocidad fluctua cada frame; informar como mucho cada
        // 30 s y solo si el retardo cambio >= 2 min (antes inundaba stderr).
        const bool changedEnough = lastDelayMin < 0 || std::abs(dm - lastDelayMin) >= 2;
        if (changedEnough &&
            (lastDelayPrint < 0.0 || nowForStatus - lastDelayPrint >= 30.0)) {
            lastDelayMin = dm;
            lastDelayPrint = nowForStatus;
            std::fprintf(stderr, "[Wind] L1 propagation %d min (x/v, v=%.0f km/s)\n",
                         dm, dw.sample.speed);
        }
    }

    // Viento solar: refrescar la orientacion/longitud/color de las flechas cuando
    // cambie el sol o los datos (throttle ~2s, para no reconstruir el mesh cada frame).
    static double lastArrow = -1.0;
    if (impl->swArrowsVisible && (lastArrow < 0 || (now - lastArrow) > 2.0)) {
        // DW.20: dato propagado L1 si hay muestra llegada; si no, DEFAULTS
        // declarados del modulo (muestra vacia), nunca el latest no propagado.
        const bool windFresh = impl->windStateInfo.status == wind::Status::Fresh;
        SolarWindSample swDefault;
        swDefault.speed = wind::kDefaultSpeed;
        swDefault.density = wind::kDefaultDensity;
        swDefault.bz = wind::kDefaultBz;
        const SolarWindSample sw = (dw.available && windFresh) ? dw.sample : swDefault;
        impl->solarWindLayer.updateArrowData(sw.speed, sw.bz, sw.density,
                                             impl->sunDirection, impl->swArrowMode);
        impl->solarWindLayer.setArrowScale(impl->swArrowScale);
        lastArrow = now;
    }

    // Faraday: refrescar vectores con el TEC local (throttle ~2s).
    static double lastFaraday = -1.0;
    if (impl->faradayVisible && (lastFaraday < 0 || (now - lastFaraday) > 2.0)) {
        static const GridData kNoGrid{};
        const GridData& tecg = impl->lastTec ? impl->lastTec->grid : kNoGrid;
        impl->faradayLayer.updateData(tecg, 15.0f,
                                      impl->sunDirection, impl->faradayMode);
        impl->faradayLayer.setScale(impl->faradayScale);
        lastFaraday = now;
    }

    // Geospace (port web): alimentar Dst/AE/Sol y reconstruir si cambiaron.
    // Los setters llevan throttle interno; update() solo rehace el VBO sucio.
    if (impl->geospace.hasVisible()) {
        const IndexSnapshot& snap = impl->lastIndices ? impl->lastIndices->snap
                                                      : IndexSnapshot{};
        impl->geospace.setDst(snap.valid ? snap.dst : 0.0f);
        const float aeProxy = (impl->lastRadio && impl->lastRadio->latest.valid)
                                  ? impl->lastRadio->latest.ae
                                  : 0.0f;
        // Lote 5A: si el AE real de Kyoto esta disponible se usa tal cual
        // (el ultimo minuto publicado, con su retraso declarado en la matriz de
        // proveedores). Sin el, se conserva el proxy por Kp ya existente.
        float aeNow = aeProxy;
        if (impl->aeSnap.valid && !impl->aeSnap.samples.empty())
            aeNow = impl->aeSnap.samples.back().ae;
        impl->geospace.setAe(aeNow);
        impl->geospace.setSunDirection(impl->sunDirection);
        impl->geospace.update();
    }

    // Lote 2: magnetosfera. Shue-1998 necesita viento solar + direccion del
    // Sol; sin muestra valida se dejan los defaults del modulo (400 km/s,
    // 5 cm^-3, Bz 0), porque Dp = 0 daria una cavidad absurda.
    if (impl->magnetosphere.visible()) {
        const bool freshswMag = impl->windStateInfo.status == wind::Status::Fresh;
        const SolarWindSample swMag = (dw.available && freshswMag)
            ? dw.sample : SolarWindSample{};
        if (swMag.valid && swMag.speed > 0.0f && freshswMag) {
            impl->magnetosphere.setSolarWind(swMag.speed, swMag.density, swMag.bz);
        }
        else {
            impl->magnetosphere.setSolarWind(wind::kDefaultSpeed, wind::kDefaultDensity,
                                  wind::kDefaultBz);
        }
        impl->magnetosphere.setSunDirection(impl->sunDirection);
        impl->magnetosphere.update();
    }

    // Lote 5E: rio de viento solar (400 particulas). Misma regla de datos que la
    // magnetosfera: sin muestra valida se conservan los defaults declarados del
    // modulo (400 km/s, 5 cm^-3, Bz 0) en vez de inventar un viento. El flujo
    // deriva a v*60 (exageracion declarada) y se abre alrededor de la misma
    // superficie Shue que dibuja la magnetopausa.
    if (impl->swRiver.visible()) {
        const bool freshswRiv = impl->windStateInfo.status == wind::Status::Fresh;
        const SolarWindSample swRiv = (dw.available && freshswRiv)
            ? dw.sample : SolarWindSample{};
        if (swRiv.valid && swRiv.speed > 0.0f && freshswRiv) {
            impl->swRiver.setSolarWind(swRiv.speed, swRiv.density, swRiv.bz);
        }
        else {
            impl->swRiver.setSolarWind(wind::kDefaultSpeed, wind::kDefaultDensity,
                                  wind::kDefaultBz);
        }
        impl->swRiver.setSunDirection(impl->sunDirection);
        impl->swRiver.update(dt);
    }

    // Lote 2: cinturones de radiacion. Kp mueve el toro externo y el reloj
    // arrastra la fase de deriva (protones al oeste, electrones al este).
    // Lote 5C trae el catalogo DONKI RBE (eventos), no una serie de flujo de
    // electrones: el brillo del cinturon externo sigue en 0 porque no hay
    // medida de flujo que lo justifique (un evento del catalogo no es un
    // valor de intensidad).
    if (impl->vanAllen.visible()) {
        impl->vanAllen.setAxis(v10bDipoleAxis());
        const IndexSnapshot& snapVa = impl->lastIndices ? impl->lastIndices->snap
                                                        : IndexSnapshot{};
        impl->vanAllen.setKp(snapVa.valid ? snapVa.kp : 0.0f);
        impl->vanAllen.setRbeGlow(0.0f);
        impl->vanAllen.setTimeSeconds((float)now);
        impl->vanAllen.update();
    }

    // Lote 3: capas con datos externos. Descarga mientras la capa esta visible
    // O el panel Geospace esta abierto (el panel necesita los snapshots aunque
    // la capa 3D este apagada) y respeta su intervalo (WSPR 5 min, avisos NWS
    // 5 min, ENLIL 30 min). Al encender una casilla o abrir el panel se fuerza
    // el primer fetch. Sin red el adaptador conserva el ultimo snapshot real o
    // queda vacio: la UI lo declara y la capa no dibuja nada.
    const double tNow = (double)std::time(nullptr);
    // Abrir el panel Geospace o desplegar "Provider status" cuenta como
    // interes en las tres fuentes: fuerza el primer fetch y mantiene el
    // refresco mientras sigan abiertos.
    const bool justOpened = (impl->geoPanelOpen && !impl->geoPanelWasOpen) ||
                            (impl->provStatusOpen && !impl->provStatusWasOpen);

    if ((impl->wsprVisible && !impl->wsprWasVisible) || justOpened)
        impl->wsprNextFetch = 0.0;
    if ((impl->cmeVisible && !impl->cmeWasVisible) || justOpened)
        impl->cmeNextFetch = 0.0;
    if ((impl->whistlerVisible && !impl->whistlerWasVisible) || justOpened)
        impl->stormNextFetch = 0.0;
    impl->wsprWasVisible = impl->wsprVisible;
    impl->cmeWasVisible = impl->cmeVisible;
    impl->whistlerWasVisible = impl->whistlerVisible;
    impl->geoPanelWasOpen = impl->geoPanelOpen;
    impl->provStatusWasOpen = impl->provStatusOpen;

    if (impl->wsprVisible || impl->geoPanelOpen || impl->provStatusOpen) {
        if (now >= impl->wsprNextFetch && !impl->wsprAdapter.isFetching()) {
            impl->wsprAdapter.fetchAsync(tNow);
            impl->wsprNextFetch = now + 300.0;
        }
        if (impl->wsprAdapter.getLastFetchTime() != impl->wsprSnapTime) {
            impl->wsprSnap = impl->wsprAdapter.getSnapshot();
            impl->wsprSnapTime = impl->wsprAdapter.getLastFetchTime();
        }
    }
    if (impl->wsprVisible) {
        impl->wsprArcs.setSnapshot(impl->wsprSnap.spots, tNow);
        impl->wsprArcs.update();
    }

    if (impl->cmeVisible || impl->geoPanelOpen || impl->provStatusOpen) {
        if (now >= impl->cmeNextFetch && !impl->cmeAdapter.isFetching()) {
            impl->cmeAdapter.fetchAsync(tNow);
            impl->cmeNextFetch = now + 1800.0;
        }
        if (impl->cmeAdapter.getLastFetchTime() != impl->cmeSnapTime) {
            impl->cmeSnap = impl->cmeAdapter.getSnapshot();
            impl->cmeSnapTime = impl->cmeAdapter.getLastFetchTime();
        }
    }
    if (impl->cmeVisible) {
        const CmeEvent& ev = impl->cmeSnap.event;
        impl->cme.setEvent(ev, impl->cmeSnap.hasEvent);
        impl->cme.setSunDirection(impl->sunDirection);
        impl->cme.setProgress(CmeAdapter::cmeProgress(ev.startUtc, ev.arrivalUtc, tNow));
        impl->cme.update();
    }

    if (impl->whistlerVisible || impl->geoPanelOpen || impl->provStatusOpen) {
        if (now >= impl->stormNextFetch && !impl->stormAdapter.isFetching()) {
            impl->stormAdapter.fetchAsync(tNow);
            impl->stormNextFetch = now + 300.0;
        }
        if (impl->stormAdapter.getLastFetchTime() != impl->stormSnapTime) {
            impl->stormSnap = impl->stormAdapter.getSnapshot();
            impl->stormSnapTime = impl->stormAdapter.getLastFetchTime();
        }
    }
    if (impl->whistlerVisible) {
        impl->whistlers.setCells(impl->stormSnap.cells);
        impl->whistlers.update();
    }

    // Lote 4C: fulguraciones DONKI. Igual que el lote 3: solo se pide red
    // mientras el panel Geospace o la matriz de proveedores estan abiertos.
    if (impl->geoPanelOpen || impl->provStatusOpen) {
        if (justOpened) impl->flareNextFetch = 0.0;
        if (now >= impl->flareNextFetch && !impl->flareAdapter.isFetching()) {
            impl->flareAdapter.fetchAsync(tNow);
            impl->flareNextFetch = now + 1800.0;
        }
        if (impl->flareAdapter.getLastFetchTime() != impl->flareSnapTime) {
            impl->flareSnap = impl->flareAdapter.getSnapshot();
            impl->flareSnapTime = impl->flareAdapter.getLastFetchTime();
        }
    }
    // Lote 5C: catalogo RBE (DONKI). Misma regla que las fulguraciones: red
    // solo con el panel Geospace o la matriz desplegados.
    if (impl->geoPanelOpen || impl->provStatusOpen) {
        if (justOpened) impl->rbeNextFetch = 0.0;
        if (now >= impl->rbeNextFetch && !impl->rbeAdapter.isFetching()) {
            impl->rbeAdapter.fetchAsync(tNow);
            impl->rbeNextFetch = now + 1800.0;
        }
        if (impl->rbeAdapter.getLastFetchTime() != impl->rbeSnapTime) {
            impl->rbeSnap = impl->rbeAdapter.getSnapshot();
            impl->rbeSnapTime = impl->rbeAdapter.getLastFetchTime();
        }
    }
    // Lote 5A: AE real de Kyoto. Solo se pide con los electrojets encendidos o
    // los paneles de estado abiertos. Cadencia lenta (30 min): el fichero
    // publicado cambia como mucho una vez al dia y el walk-back puede tardar
    // ~16 s. Sin dato, la capa sigue con el proxy por Kp ya existente.
    if (impl->electrojetVisible || impl->geoPanelOpen || impl->provStatusOpen) {
        if (justOpened) impl->aeNextFetch = 0.0;
        if (now >= impl->aeNextFetch && !impl->aeAdapter.isFetching()) {
            impl->aeAdapter.fetchAsync(tNow);
            impl->aeNextFetch = now + 1800.0;
        }
        if (impl->aeAdapter.getLastFetchTime() != impl->aeSnapTime) {
            impl->aeSnap = impl->aeAdapter.getSnapshot();
            impl->aeSnapTime = impl->aeAdapter.getLastFetchTime();
        }
    }
    // Lote 4B: imagenes solares (LASCO C2 + D-RAP). Solo con la ventana
    // abierta; Refresh adelanta el siguiente intento.
    if (impl->solKick.exchange(false)) impl->solNextFetch = 0.0;
    if (impl->solarPanelOpen) {
        impl->solUsed = true;
        if (now >= impl->solNextFetch && !impl->solImages.isFetching()) {
            impl->solImages.fetchAsync(tNow);
            impl->solNextFetch = now + 900.0;
        }
    }
    // Lote 4A: satelites TLE. Solo con la capa visible. El adaptador aplica la
    // puerta de C2a (cache <6 h = cero red; 301/403/404/5xx = bloqueo 2 h) y
    // sirve cache hasta 72 h si la fuente viva falla. getGeneration() evita
    // copiar 16k filas por frame: solo al instalar un snapshot valido nuevo.
    if (impl->satVisible) {
        if (now >= impl->satNextFetch && !impl->satAdapter.isFetching()) {
            impl->satAdapter.fetchAsync(tNow);
            // Valor provisional corto: el definitivo se calcula cuando el
            // fetch termine. Programarlo aqui leeria el bloqueo PROVISIONAL del
            // write-ahead (+2 h) y convertiria el reintento de 5 min de un
            // fallo blando en una hora.
            impl->satNextFetch = now + 60.0;
            impl->satSchedulePending = true;
        }
        // Recálculo determinista: NO se depende de observar el flanco. Con una
        // cache joven el fetch puede terminar en microsegundos, antes de esta
        // lectura, y el flanco no se veria: el adaptador se despertaria cada
        // minuto (hilo + lectura de disco) sin necesidad.
        if (impl->satSchedulePending && !impl->satAdapter.isFetching()) {
            const double nextNet = impl->satAdapter.nextNetworkUtc(tNow);
            const double waitSec = std::max(60.0, std::min(3600.0, nextNet - tNow));
            impl->satNextFetch = now + waitSec;
            impl->satSchedulePending = false;
        }
        const unsigned long gen = impl->satAdapter.getGeneration();
        if (gen != impl->satGeneration) {
            impl->satGeneration = gen;
            impl->satSnap = impl->satAdapter.getSnapshot();
            impl->satSnapTime = impl->satAdapter.getLastFetchTime();
            impl->satLayer.setSnapshot(impl->satSnap, tNow);
        }
        impl->satLayer.update(tNow);
    }

    // Lote 5B: Voyager (JPL Horizons). Solo con la ventana abierta o la matriz
    // desplegada; 6 h entre intentos (la deriva es ~0.01 AU/dia) y el Refresh
    // del panel adelanta el siguiente. Un fallo no borra el ultimo rango real.
    if (impl->voyagerKick.exchange(false)) impl->voyagerNextFetch = 0.0;
    if (impl->voyagerPanelOpen || impl->provStatusOpen) {
        if (justOpened) impl->voyagerNextFetch = 0.0;
        if (now >= impl->voyagerNextFetch && !impl->voyagerAdapter.isFetching()) {
            impl->voyagerAdapter.fetchAsync(tNow);
            impl->voyagerNextFetch = now + 21600.0;
        }
        if (impl->voyagerAdapter.getLastFetchTime() != impl->voyagerSnapTime) {
            impl->voyagerSnap = impl->voyagerAdapter.getSnapshot();
            impl->voyagerSnapTime = impl->voyagerAdapter.getLastFetchTime();
        }
    }

    // Slice QTH-DX: seguir cambios de endpoints (el volumen va cada 5 s).
    if (impl->sliceOn) rebuildSlice(false);
}

