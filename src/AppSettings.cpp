// IMP-4a: I/O de settings de App (serializar/guardar/cargar + cache dir).
#include "AppImpl.h"

#include "Utils/SettingsSchema.h"

#include <set>

std::string App::serializeSettings() {
        std::string out;
    out.reserve(4096);
    auto emit = [&out](const char* fmt, ...) {
        va_list ap;
        va_start(ap, fmt);
        int n = std::vsnprintf(nullptr, 0, fmt, ap);
        va_end(ap);
        if (n <= 0) return;
        std::string buf((size_t)n + 1, '\0');
        va_start(ap, fmt);
        std::vsnprintf(buf.data(), buf.size(), fmt, ap);
        va_end(ap);
        out.append(buf.data(), (size_t)n);
    };
    emit("ionolive2\n");   // M1: bloomIntensity lineal (v1 = cuadratica)
    emit("mapVariable %d\n", impl->mapVariable);
    emit("manualColormap %d\n", impl->manualColormap);
    emit("colormapOverride %d\n", impl->colormapOverride ? 1 : 0);
    emit("tecOpacity %g\n", (double)impl->tecOpacity);
    emit("altKm %g\n", (double)impl->altKm);
    emit("giroMode %d\n", impl->giroMode);
    emit("giroPointSize %g\n", (double)impl->giroPointSize);
    emit("aurOpacity %g\n", (double)impl->aurOpacity);
    emit("showEarth %d\n", impl->showEarth ? 1 : 0);
    emit("showTerminator %d\n", impl->terminatorVisible ? 1 : 0);
    emit("showAtmosphere %d\n", impl->showAtmosphere ? 1 : 0);
    emit("atmoQuality %d\n", impl->atmoQuality);      // M6 (plan 9.4)
    emit("physicalSkyEnabled %d\n", impl->physicalSkyEnabled ? 1 : 0);
    emit("atmoIntensity %g\n", (double)impl->atmoIntensity);
    emit("showStars %d\n", impl->showStars ? 1 : 0);
    emit("nightLevel %g\n", (double)impl->nightLevel);
    emit("cloudAmt %g\n", (double)impl->cloudAmt);
    emit("bloomEnabled %d\n", impl->bloomEnabled ? 1 : 0);
    emit("bloomThreshold %g\n", (double)impl->bloomThreshold);
    emit("bloomIntensity %g\n", (double)impl->bloomIntensity);
    emit("bloomStrength %g\n", (double)impl->bloomStrength);
    emit("toneMap %d\n", impl->toneMap ? 1 : 0);
    emit("godraysEnabled %d\n", impl->godraysEnabled ? 1 : 0);   // M'-2
    emit("exposure %g\n", (double)impl->exposure);
    emit("cinematicGrade %d\n", impl->cinematicGrade ? 1 : 0);
    emit("gradeGrain %g\n", (double)impl->gradeGrain);
    emit("gradeVignette %g\n", (double)impl->gradeVignette);
    emit("gradeCA %g\n", (double)impl->gradeCA);
    emit("lut3dEnabled %d\n", impl->lut3dEnabled ? 1 : 0);
    emit("dofEnabled %d\n", impl->dofEnabled ? 1 : 0);
    emit("dofStrength %g\n", (double)impl->dofStrength);
    emit("lutContrast %g\n", (double)impl->lutContrast);
    emit("lutSaturation %g\n", (double)impl->lutSaturation);
    emit("lutLift %g\n", (double)impl->lutLift);
    emit("bloomMipEnabled %d\n", impl->bloomMipEnabled ? 1 : 0);
    emit("msaaSamples %d\n", impl->msaaSamples);
    emit("reliefOn %d\n", impl->reliefOn ? 1 : 0);
    emit("reliefAmp %g\n", (double)impl->reliefAmp);
    emit("stormSwell %d\n", impl->stormSwell ? 1 : 0);
    emit("outerShell %d\n", impl->outerShell ? 1 : 0);
    emit("shellOpacity %g\n", (double)impl->shellOpacity);
    emit("shellColormap %d\n", impl->shellColormap);
    emit("refShellsVisible %d\n", impl->refShellsVisible ? 1 : 0);
    emit("dstRingVisible %d\n", impl->dstRingVisible ? 1 : 0);
    emit("electrojetVisible %d\n", impl->electrojetVisible ? 1 : 0);
    emit("greylineVisible %d\n", impl->greylineVisible ? 1 : 0);
    emit("magnetosphereVisible %d\n", impl->magnetosphereVisible ? 1 : 0);
    emit("thickFieldLines %d\n", impl->thickFieldLines ? 1 : 0);
    emit("magnetosphereFieldLineV2 %d\n", impl->magnetosphereFieldLineV2 ? 1 : 0);
    emit("magnetosphereMouthFunnel %d\n", impl->magnetosphereMouthFunnel ? 1 : 0);
    emit("temporalAccum %d\n", impl->temporalAccum ? 1 : 0);
    emit("frameStats %d\n", impl->frameStatsEnabled ? 1 : 0);   // M-7
    emit("swRiverVisible %d\n", impl->swRiverVisible ? 1 : 0);
    emit("instancedParticles %d\n", impl->instancedParticles ? 1 : 0);
    emit("windStateMode %d\n", impl->windStateMode ? 1 : 0);
    emit("tfSimulation %d\n", impl->tfSimulation ? 1 : 0);
    emit("vanAllenVisible %d\n", impl->vanAllenVisible ? 1 : 0);
    emit("westFordVisible %d\n", impl->westFordVisible ? 1 : 0);
    emit("wsprArcsVisible %d\n", impl->wsprVisible ? 1 : 0);
    emit("cmeLayerVisible %d\n", impl->cmeVisible ? 1 : 0);
    emit("whistlerVisible %d\n", impl->whistlerVisible ? 1 : 0);
    emit("satellitesVisible %d\n", impl->satVisible ? 1 : 0);   // Lote 4A
    emit("satellites_group %s\n", impl->satGroups.c_str());      // C2b
    emit("swArrowsVisible %d\n", impl->swArrowsVisible ? 1 : 0);
    emit("swArrowMode %d\n", impl->swArrowMode);
    emit("swArrowScale %g\n", (double)impl->swArrowScale);
    emit("faradayVisible %d\n", impl->faradayVisible ? 1 : 0);
    emit("faradayMode %d\n", impl->faradayMode);
    emit("faradayScale %g\n", (double)impl->faradayScale);
    emit("auroraVisible %d\n", impl->auroraVisible ? 1 : 0);
    emit("auroraCurtainsEnabled %d\n", impl->auroraCurtainsEnabled ? 1 : 0);
    emit("dLayerEnabled %d\n", impl->dLayerEnabled ? 1 : 0);
    emit("plasmaEnabled %d\n", impl->plasmaEnabled ? 1 : 0);
    emit("anomalyEnabled %d\n", impl->anomalyEnabled ? 1 : 0);
    emit("toiEnabled %d\n", impl->toiEnabled ? 1 : 0);
    emit("heliosphereView %d\n", impl->heliosphereView ? 1 : 0);
    emit("probeMarkersEnabled %d\n", impl->probeMarkersEnabled ? 1 : 0);
    emit("moonCrossingEnabled %d\n", impl->moonCrossingEnabled ? 1 : 0);
    emit("es3dEnabled %d\n", impl->es3dEnabled ? 1 : 0);
    emit("tecVisible %d\n", impl->tecVisible ? 1 : 0);
    emit("giroStationsVisible %d\n", impl->giroStationsVisible ? 1 : 0);
    emit("cineSpeed %g\n", (double)impl->cineSpeed);
    emit("replaySpeed %g\n", (double)impl->replaySpeed);
    emit("volumeVisible %d\n", impl->volumeVisible ? 1 : 0);
    emit("pipVisible %d\n", impl->pipVisible ? 1 : 0);
    emit("volumeMode %d\n", impl->volumeMode);
    emit("isoBands %d\n", impl->isoBands ? 1 : 0);
    emit("sliceSrc %d\n", impl->sliceSrc);
    emit("sliceLatA %g\n", (double)impl->sliceLatA);
    emit("sliceLonA %g\n", (double)impl->sliceLonA);
    emit("sliceLatB %g\n", (double)impl->sliceLatB);
    emit("sliceLonB %g\n", (double)impl->sliceLonB);
    emit("labelsVisible %d\n", impl->labelsVisible ? 1 : 0);
    emit("explodeFactor %g\n", (double)impl->explodeFactor);
    emit("peakShellVisible %d\n", impl->peakShellVisible ? 1 : 0);
    emit("tecColVisible %d\n", impl->tecColVisible ? 1 : 0);
    emit("volumeOpacity %g\n", (double)impl->volumeOpacity);
    emit("sliceOn %d\n", impl->sliceOn ? 1 : 0);
    emit("camRX %g\n", (double)impl->camera.rotateX);
    emit("camRY %g\n", (double)impl->camera.rotateY);
    emit("camDist %g\n", (double)impl->camera.distance);
    emit("pinned %s\n", impl->pinnedCode.empty() ? "-" : impl->pinnedCode.c_str());
    emit("hfTx %s\n", impl->hfTxCode.empty() ? "-" : impl->hfTxCode.c_str());
    emit("hfRx %s\n", impl->hfRxCode.empty() ? "-" : impl->hfRxCode.c_str());
    // Cache configurable: persistir SOLO si difiere del defecto ("cache");
    // guardar siempre congelaria el defecto en los cfg existentes si cambiara.
    if (paths::cacheRootString() != "cache")
        emit("cacheDir %s\n", paths::cacheRootString().c_str());
    emit("hfTraceVisible %d\n", impl->hfTraceVisible ? 1 : 0);   // M8 (plan 11.4)
    emit("hfFreqMHz %g\n", (double)impl->hfFreqMHz);
    emit("sunVisible %d\n", impl->sunVisible.load() ? 1 : 0);   // [P0-5]
    emit("sunProduct %d\n", impl->sunProduct.load());   // [P0-5]
    emit("helioOpacity %g\n", (double)impl->helioOpacity);   // M11
    emit("sunProduct %d\n", impl->sunProduct.load());   // M11 [P0-5]
    emit("sunWinX %g\n", (double)impl->sunGeom.x);   // M11
    emit("sunWinY %g\n", (double)impl->sunGeom.y);   // M11
    emit("sunWinW %g\n", (double)impl->sunGeom.w);   // M11
    emit("sunWinH %g\n", (double)impl->sunGeom.h);   // M11
    emit("geoPanelOpen %d\n", impl->geoPanelOpen ? 1 : 0);   // Lote 3
    emit("geoWinX %g\n", (double)impl->geoGeom.x);   // Lote 3
    emit("geoWinY %g\n", (double)impl->geoGeom.y);
    emit("geoWinW %g\n", (double)impl->geoGeom.w);
    emit("geoWinH %g\n", (double)impl->geoGeom.h);
    emit("solarPanelOpen %d\n", impl->solarPanelOpen ? 1 : 0);   // Lote 4B
    emit("solWinX %g\n", (double)impl->solGeom.x);
    emit("solWinY %g\n", (double)impl->solGeom.y);
    emit("solWinW %g\n", (double)impl->solGeom.w);
    emit("solWinH %g\n", (double)impl->solGeom.h);
    emit("parkerPanelOpen %d\n", impl->parkerPanelOpen ? 1 : 0);   // Lote 5D
    emit("parkWinX %g\n", (double)impl->parkGeom.x);
    emit("parkWinY %g\n", (double)impl->parkGeom.y);
    emit("parkWinW %g\n", (double)impl->parkGeom.w);
    emit("parkWinH %g\n", (double)impl->parkGeom.h);
    emit("voyagerPanelOpen %d\n", impl->voyagerPanelOpen ? 1 : 0);   // Lote 5B
    emit("voyWinX %g\n", (double)impl->voyagerGeom.x);
    emit("voyWinY %g\n", (double)impl->voyagerGeom.y);
    emit("voyWinW %g\n", (double)impl->voyagerGeom.w);
    emit("voyWinH %g\n", (double)impl->voyagerGeom.h);
    emit("tourSpanish %d\n", impl->tourSpanish ? 1 : 0);   // idioma del overlay del tour
    emit("tecCacheEnabled %d\n", impl->tecCacheEnabled.load() ? 1 : 0);   // M10 [P0-5]
    emit("tecCacheMaxAgeH %g\n", (double)impl->tecCacheMaxAgeH);   // M10
    emit("tecDepthSlots %d\n", glotbf::kDepth72h);   // DW.17: siempre maximo
    return out;
}

void App::saveSettings() {
    const std::string out = serializeSettings();
    if (!settings::atomicWriteText(settings::settingsPath(), out)) return;
    impl->lastSavedSettings = out;
}

void App::applyCacheDirectory() {
    // Primera lectura de settings.cfg del arranque: SOLO la clave cacheDir
    // (el resto lo aplica loadSettings mas tarde, con la GUI ya disponible).
    for (const std::string& line : settings::readAllLines(settings::settingsPath())) {
        std::string dir;
        if (appcfg::parseCacheDirLine(line.c_str(), dir)) {
            paths::setCacheRoot(dir);
            break;
        }
    }
}

// M-10 tour v2: aplica lineas en sintaxis settings.cfg EN MEMORIA (sin tocar
// el fichero). Es el mismo parser que loadSettings usa para el fichero real:
// una sola fuente de mapeo clave -> estado.
void App::applySettingsLines(const std::vector<std::string>& cfgLines) {
    std::string dirBuf;   // raiz del cache (Paths.h): ruta con espacios posibles
    char key[64];
    double v;
    auto clB = [](double x) { return x != 0.0; };
    std::set<std::string> seenSettingsKeys;
    for (size_t li = 0; li < cfgLines.size(); ++li) {

        const std::string& line = cfgLines[li];
        if (sscanf(line.c_str(), "pinned %63s", key) == 1) {
            if (std::string(key) != "-") impl->pinnedCode = key;
            continue;
        }
        char hbuf[16];
        if (sscanf(line.c_str(), "hfTx %15s", hbuf) == 1) {
            impl->hfTxCode = (std::string(hbuf) == "-") ? std::string() : hbuf;
            continue;
        }
        if (sscanf(line.c_str(), "hfRx %15s", hbuf) == 1) {
            impl->hfRxCode = (std::string(hbuf) == "-") ? std::string() : hbuf;
            continue;
        }
        // C2b: valor de TEXTO (lista de grupos), no numerico. setGroups
        // descarta claves desconocidas y vuelve a `active` si no queda ninguna.
        char gbuf[64];
        if (sscanf(line.c_str(), "satellites_group %63s", gbuf) == 1) {
            impl->satGroups = gbuf;
            impl->satAdapter.setGroups(splitGroups(impl->satGroups));
            continue;
        }
        // Cache configurable: raiz de la familia "cache" (Paths.h). Idempotente
        // con applyCacheDirectory (el reload de la GUI re-aplica la misma ruta).
        if (appcfg::parseCacheDirLine(line.c_str(), dirBuf)) {
            paths::setCacheRoot(dirBuf);
            continue;
        }
        // M-10b: numero estricto (sin "12abc", inf ni nan) en vez del sscanf
        // parcial; un valor invalido se avisa en vez de ignorarse en silencio.
        const char* lp = line.c_str();
        while (*lp == ' ' || *lp == '\t') ++lp;
        const char* ke = lp;
        while (*ke && *ke != ' ' && *ke != '\t') ++ke;
        if (ke == lp) continue;
        const std::string k(lp, ke);
        if (!settings::parseNumber(std::string(ke), v)) {
            fprintf(stderr, "[settings] valor no numerico para %s (ignorada)\n", k.c_str());
            continue;
        }
        // M-10a: nada de fallos silenciosos en settings.cfg. Una clave typo o
        // repetida se avisa (no es fatal: se conserva el comportamiento previo).
        if (!seenSettingsKeys.insert(k).second)
            fprintf(stderr, "[settings] clave duplicada (gana la ultima): %s\n", k.c_str());
        // M-10c: el esquema tipado solo EXPLICA; el valor aplicado es el mismo.
        if (const schemastg::Spec* spec = schemastg::find(k)) {
            std::string why;
            const double norm = schemastg::coerce(*spec, v, why);
            if (!why.empty())
                fprintf(stderr, "[settings] %s=%g: %s -> %g\n", k.c_str(), v, why.c_str(), norm);
            v = norm;
        }
        if (k == "mapVariable") impl->mapVariable = glm::clamp((int)v, 0, 11);  // M-IRTAM-F2 (P4: 8-9 IRTAM; B0B1: 10-11)
        else if (k == "manualColormap") impl->manualColormap = glm::clamp((int)v, 0, 3);
        else if (k == "colormapOverride") impl->colormapOverride = clB(v);
        else if (k == "tecOpacity") impl->tecOpacity = glm::clamp((float)v, 0.0f, 2.0f);
        else if (k == "altKm") impl->altKm = glm::clamp((float)v, 100.0f, 800.0f);
        else if (k == "giroMode") impl->giroMode = glm::clamp((int)v, 0, 3);
        else if (k == "giroPointSize") impl->giroPointSize = glm::clamp((float)v, 3.0f, 30.0f);
        else if (k == "aurOpacity") impl->aurOpacity = glm::clamp((float)v, 0.0f, 1.5f);
        else if (k == "showEarth") impl->showEarth = clB(v);
        else if (k == "showTerminator") impl->terminatorVisible = clB(v);
        else if (k == "showAtmosphere") impl->showAtmosphere = clB(v);
        else if (k == "atmoQuality") impl->atmoQuality = glm::clamp((int)v, 0, 1);   // M6
        else if (k == "physicalSkyEnabled") impl->physicalSkyEnabled = clB(v);
        else if (k == "atmoIntensity") impl->atmoIntensity = glm::clamp((float)v, 0.25f, 2.0f);
        else if (k == "showStars") impl->showStars = clB(v);
        else if (k == "nightLevel") impl->nightLevel = glm::clamp((float)v, 0.05f, 1.0f);
        else if (k == "cloudAmt") impl->cloudAmt = glm::clamp((float)v, 0.0f, 1.0f);
        else if (k == "bloomEnabled") impl->bloomEnabled = clB(v);
        else if (k == "bloomThreshold") impl->bloomThreshold = glm::clamp((float)v, 0.0f, 1.0f);
        else if (k == "bloomIntensity") impl->bloomIntensity = glm::clamp((float)v, 0.0f, 3.0f);
        else if (k == "bloomStrength") impl->bloomStrength = glm::clamp((float)v, 0.0f, 2.0f);
        else if (k == "toneMap") impl->toneMap = clB(v);
        else if (k == "godraysEnabled") impl->godraysEnabled = clB(v);   // M'-2
        else if (k == "exposure") impl->exposure = glm::clamp((float)v, 0.2f, 2.5f);
        else if (k == "cinematicGrade") impl->cinematicGrade = clB(v);
        else if (k == "gradeGrain") impl->gradeGrain = glm::clamp((float)v, 0.0f, 0.15f);
        else if (k == "gradeVignette") impl->gradeVignette = glm::clamp((float)v, 0.0f, 1.0f);
        else if (k == "gradeCA") impl->gradeCA = glm::clamp((float)v, 0.0f, 0.02f);
        else if (k == "lut3dEnabled") impl->lut3dEnabled = clB(v);
        else if (k == "dofEnabled") impl->dofEnabled = clB(v);
        else if (k == "dofStrength") impl->dofStrength = glm::clamp((float)v, 0.0f, 12.0f);
        else if (k == "lutContrast") { impl->lutContrast = glm::clamp((float)v, 0.5f, 2.0f); buildLut3dTexture(impl->lut3dTexture, impl->lutContrast, impl->lutSaturation, impl->lutLift); }
        else if (k == "lutSaturation") { impl->lutSaturation = glm::clamp((float)v, 0.0f, 2.0f); buildLut3dTexture(impl->lut3dTexture, impl->lutContrast, impl->lutSaturation, impl->lutLift); }
        else if (k == "lutLift") { impl->lutLift = glm::clamp((float)v, 0.0f, 0.25f); buildLut3dTexture(impl->lut3dTexture, impl->lutContrast, impl->lutSaturation, impl->lutLift); }
        else if (k == "bloomMipEnabled") impl->bloomMipEnabled = clB(v);
        else if (k == "msaaSamples") {   // M1: solo 0/2/4 validos, resto -> 4
            int s = (int)v;
            impl->msaaSamples = (s == 0 || s == 2) ? s : 4;
        }
        else if (k == "reliefOn") impl->reliefOn = clB(v);
        else if (k == "reliefAmp") impl->reliefAmp = glm::clamp((float)v, 0.0f, 0.10f);
        else if (k == "stormSwell") impl->stormSwell = clB(v);
        else if (k == "outerShell") impl->outerShell = clB(v);
        else if (k == "shellOpacity") impl->shellOpacity = glm::clamp((float)v, 0.0f, 2.0f);
        else if (k == "shellColormap") impl->shellColormap = glm::clamp((int)v, 0, 3);
        else if (k == "refShellsVisible") impl->refShellsVisible = clB(v);
        else if (k == "dstRingVisible") impl->dstRingVisible = clB(v);
        else if (k == "electrojetVisible") impl->electrojetVisible = clB(v);
        else if (k == "greylineVisible") impl->greylineVisible = clB(v);
    else if (k == "magnetosphereVisible") impl->magnetosphereVisible = clB(v);
    else if (k == "thickFieldLines") {
        impl->thickFieldLines = clB(v);
        impl->magnetosphere.setThickLines(impl->thickFieldLines);
    }
    else if (k == "magnetosphereFieldLineV2") {
        impl->magnetosphereFieldLineV2 = clB(v);
        impl->magnetosphere.setFieldLineV2(impl->magnetosphereFieldLineV2);
    }
    else if (k == "magnetosphereMouthFunnel") {
        impl->magnetosphereMouthFunnel = clB(v);
        impl->magnetosphere.setMouthFunnel(impl->magnetosphereMouthFunnel);
    }
    else if (k == "frameStats") {
        impl->frameStatsEnabled = clB(v);
    }
    else if (k == "temporalAccum") {
        const bool was = impl->temporalAccum;
        impl->temporalAccum = clB(v);
        if (was != impl->temporalAccum) {
            impl->temporalResets = 0;   // nota 4 del veredicto
            impl->temporalClear = true;
        }
    }
    else if (k == "swRiverVisible") impl->swRiverVisible = clB(v);
    else if (k == "instancedParticles") {
        impl->instancedParticles = clB(v);
        impl->swRiver.setInstanced(impl->instancedParticles);
    }
    else if (k == "windStateMode") {
        impl->windStateMode = clB(v);
        impl->swRiver.setWindStateMode(impl->windStateMode);
    }
    else if (k == "tfSimulation") {
        impl->tfSimulation = clB(v);
        impl->swRiver.setTransformFeedback(impl->tfSimulation);
    }
    else if (k == "vanAllenVisible") impl->vanAllenVisible = clB(v);
    else if (k == "westFordVisible") impl->westFordVisible = clB(v);
    else if (k == "wsprArcsVisible") impl->wsprVisible = clB(v);
    else if (k == "cmeLayerVisible") impl->cmeVisible = clB(v);
    else if (k == "whistlerVisible") impl->whistlerVisible = clB(v);
    else if (k == "satellitesVisible") impl->satVisible = clB(v);   // Lote 4A
        else if (k == "swArrowsVisible") impl->swArrowsVisible = clB(v);
        else if (k == "swArrowMode") impl->swArrowMode = glm::clamp((int)v, 0, 1);
        else if (k == "swArrowScale") impl->swArrowScale = glm::clamp((float)v, 0.2f, 4.0f);
        else if (k == "faradayVisible") impl->faradayVisible = clB(v);
        else if (k == "faradayMode") impl->faradayMode = glm::clamp((int)v, 0, 1);
        else if (k == "faradayScale") impl->faradayScale = glm::clamp((float)v, 0.2f, 4.0f);
        else if (k == "auroraVisible") impl->auroraVisible = clB(v);
        else if (k == "auroraCurtainsEnabled") {
            impl->auroraCurtainsEnabled = clB(v);
            impl->auroraCurtains.setVisible(impl->auroraCurtainsEnabled);
        }
        else if (k == "dLayerEnabled") impl->dLayerEnabled = clB(v);
        else if (k == "plasmaEnabled") impl->plasmaEnabled = clB(v);
        else if (k == "anomalyEnabled") impl->anomalyEnabled = clB(v);
        else if (k == "toiEnabled") impl->toiEnabled = clB(v);
        else if (k == "heliosphereView") impl->heliosphereView = clB(v);
        else if (k == "probeMarkersEnabled") impl->probeMarkersEnabled = clB(v);
        else if (k == "moonCrossingEnabled") impl->moonCrossingEnabled = clB(v);
        else if (k == "es3dEnabled") impl->es3dEnabled = clB(v);
        else if (k == "tecVisible") impl->tecVisible = clB(v);
        else if (k == "sunVisible") impl->sunVisible.store(clB(v));   // [P0-5]
        else if (k == "sunProduct") impl->sunProduct.store(glm::clamp((int)v, 0, 1));   // [P0-5]
        else if (k == "helioOpacity") impl->helioOpacity = glm::clamp((float)v, 0.0f, 4.0f);   // M11
        else if (k == "sunProduct") impl->sunProduct.store(glm::clamp((int)v, 0, 1));   // M11 [P0-5]
        else if (k == "sunWinX") impl->sunGeom.x = glm::clamp((float)v, -100.0f, 3840.0f);   // M11
        else if (k == "sunWinY") impl->sunGeom.y = glm::clamp((float)v, 0.0f, 2160.0f);   // M11
        else if (k == "sunWinW") impl->sunGeom.w = glm::clamp((float)v, 200.0f, 700.0f);   // M11
        else if (k == "sunWinH") impl->sunGeom.h = glm::clamp((float)v, 200.0f, 700.0f);   // M11
        else if (k == "geoPanelOpen") impl->geoPanelOpen = clB(v);   // Lote 3
        else if (k == "geoWinX") impl->geoGeom.x = glm::clamp((float)v, -100.0f, 3840.0f);
        else if (k == "geoWinY") impl->geoGeom.y = glm::clamp((float)v, 0.0f, 2160.0f);
        else if (k == "geoWinW") impl->geoGeom.w = glm::clamp((float)v, 260.0f, 700.0f);
        else if (k == "geoWinH") impl->geoGeom.h = glm::clamp((float)v, 260.0f, 900.0f);
        else if (k == "solarPanelOpen") impl->solarPanelOpen = clB(v);   // Lote 4B
        else if (k == "solWinX") impl->solGeom.x = glm::clamp((float)v, -100.0f, 3840.0f);
        else if (k == "solWinY") impl->solGeom.y = glm::clamp((float)v, 0.0f, 2160.0f);
        else if (k == "solWinW") impl->solGeom.w = glm::clamp((float)v, 420.0f, 1400.0f);
        else if (k == "solWinH") impl->solGeom.h = glm::clamp((float)v, 260.0f, 1000.0f);
    else if (k == "parkerPanelOpen") impl->parkerPanelOpen = clB(v);   // Lote 5D
    else if (k == "parkWinX") impl->parkGeom.x = glm::clamp((float)v, -100.0f, 3840.0f);
    else if (k == "parkWinY") impl->parkGeom.y = glm::clamp((float)v, 0.0f, 2160.0f);
    else if (k == "parkWinW") impl->parkGeom.w = glm::clamp((float)v, 380.0f, 1400.0f);
    else if (k == "parkWinH") impl->parkGeom.h = glm::clamp((float)v, 240.0f, 1000.0f);
    else if (k == "voyagerPanelOpen") impl->voyagerPanelOpen = clB(v);   // Lote 5B
    else if (k == "voyWinX") impl->voyagerGeom.x = glm::clamp((float)v, -100.0f, 3840.0f);
    else if (k == "voyWinY") impl->voyagerGeom.y = glm::clamp((float)v, 0.0f, 2160.0f);
    else if (k == "voyWinW") impl->voyagerGeom.w = glm::clamp((float)v, 380.0f, 1400.0f);
    else if (k == "voyWinH") impl->voyagerGeom.h = glm::clamp((float)v, 220.0f, 1000.0f);
        else if (k == "tourSpanish") impl->tourSpanish = clB(v);
        else if (k == "tecCacheEnabled") impl->tecCacheEnabled.store(clB(v));   // M10 [P0-5]
        else if (k == "tecCacheMaxAgeH") impl->tecCacheMaxAgeH = glm::clamp((double)v, 1.0, 168.0);   // M10
        // DW.17: tecDepthSlots es fijo (432); se acepta sin aviso para no
        // marcar como desconocida una clave que la propia app escribe.
        else if (k == "tecDepthSlots") { /* no-op declarado */ }
        else if (k == "giroStationsVisible") impl->giroStationsVisible = clB(v);
        else if (k == "cineSpeed") impl->cineSpeed = glm::clamp((float)v, 0.005f, 0.30f);
        else if (k == "replaySpeed") impl->replaySpeed = glm::clamp((float)v, 0.5f, 8.0f);
        else if (k == "volumeVisible") impl->volumeVisible = clB(v);
        else if (k == "pipVisible") impl->pipVisible = clB(v);
        else if (k == "volumeMode") impl->volumeMode = glm::clamp((int)v, 0, 1);
        else if (k == "isoBands") impl->isoBands = clB(v);
        else if (k == "sliceSrc") impl->sliceSrc = glm::clamp((int)v, 0, 2);
        else if (k == "sliceLatA") impl->sliceLatA = glm::clamp((float)v, -90.0f, 90.0f);
        else if (k == "sliceLonA") impl->sliceLonA = glm::clamp((float)v, -180.0f, 180.0f);
        else if (k == "sliceLatB") impl->sliceLatB = glm::clamp((float)v, -90.0f, 90.0f);
        else if (k == "sliceLonB") impl->sliceLonB = glm::clamp((float)v, -180.0f, 180.0f);
        else if (k == "labelsVisible") impl->labelsVisible = clB(v);
        else if (k == "explodeFactor") impl->explodeFactor = glm::clamp((float)v, 1.0f, 5.0f);
        else if (k == "peakShellVisible") impl->peakShellVisible = clB(v);
        else if (k == "tecColVisible") impl->tecColVisible = clB(v);
        else if (k == "volumeOpacity") impl->volumeOpacity = glm::clamp((float)v, 0.0f, 2.5f);
        else if (k == "sliceOn") impl->sliceOn = clB(v);
        else if (k == "camRX") impl->camera.rotateX = glm::clamp((float)v, -1.5f, 1.5f);
        else if (k == "camRY") impl->camera.rotateY = (float)v;
        else if (k == "camDist") impl->camera.distance = glm::clamp((float)v, 1.5f,
                                                                    impl->heliosphereView ? 200.0f : 45.0f);
        else if (k == "hfTraceVisible") impl->hfTraceVisible = clB(v);   // M8 (plan 11.4)
        else if (k == "hfFreqMHz") impl->hfFreqMHz = glm::clamp((float)v, 1.0f, 30.0f);
        else fprintf(stderr, "[settings] clave desconocida: %s\n", k.c_str());
    
    }
}

void App::loadSettings() {
    const std::string cfgPath = settings::settingsPath();
    FILE* f = fopen(cfgPath.c_str(), "r");
    if (!f) return;
    char tag[32] = {0};
    if (!fgets(tag, sizeof(tag), f)) { fclose(f); return; }
    // M1: ionolive2 = intensidad de bloom LINEAL. Un ionolive1 se acepta y se
    // marca para la migracion I-cuadrado (al final del parseo: I' = I^2,
    // la efectiva vieja era I^2 al aplicarse en H y V); una tag
    // desconocida se ignora como siempre (binario viejo + cfg v2 -> defaults).
    bool legacyBloom = false;
    if (std::string(tag).find("ionolive2") != std::string::npos) {
        // formato actual (post-M1)
    } else if (std::string(tag).find("ionolive1") != std::string::npos) {
        legacyBloom = true;
    } else { fclose(f); return; }
    fclose(f);
    const std::vector<std::string> cfgLines = settings::readAllLines(cfgPath);
    if (cfgLines.size() > 1)
        applySettingsLines(
            std::vector<std::string>(cfgLines.begin() + 1, cfgLines.end()));
    if (legacyBloom) {
        // D1 (v2.1, correccion tras la auditoria M1 de MUSE): la intensidad
        // EFECTIVA vieja era bloomIntensity^2 (u_intensity se aplicaba en H
        // y en V); el pipeline nuevo la aplica UNA vez (u_pass==1), luego
        // conservar el look exige I' = I^2 (NO sqrt: la v2 del plan tenia
        // la formula invertida y dejaba ~+74% de glow). El proximo save ya
        // escribe ionolive2 y la migracion no vuelve a correr (u_pass).
        float legacyI = glm::clamp(impl->bloomIntensity, 0.0f, 3.0f);
        impl->bloomIntensity = glm::clamp(legacyI * legacyI, 0.0f, 3.0f);
        printf("[App] settings v1 -> v2: bloomIntensity migrada (I^2) = %.4f\n",
               (double)impl->bloomIntensity);
    }
    // Release-prep: migracion del default viejo 0.35 -> 0.72 (solo el valor
    // exacto +-0.001; gustos preservados). El proximo save escribe 0.72.
    if (std::fabs(impl->bloomThreshold - 0.35f) <= 0.001f) {
        impl->bloomThreshold = 0.72f;
        printf("[App] settings: bloomThreshold 0.35 -> 0.72 (default M9e)\n");
    }
    // C2b: el ADAPTADOR manda tras el arranque. setGroups aplica el saneado
    // completo (claves desconocidas fuera, dedup, y `active` descarta al
    // resto); la cadena de la UI se reconstruye desde groups() para que un
    // settings.cfg antiguo con "active,stations" no deje a la UI mostrando
    // una cadena que no corresponde a ninguna seleccion real.
    {
        std::vector<std::string> keys = splitGroups(impl->satGroups);
        if (!keys.empty()) impl->satAdapter.setGroups(keys);
        impl->satGroups = joinGroups(impl->satAdapter.groups());
    }
    printf("[App] settings.cfg loaded\n");
}
