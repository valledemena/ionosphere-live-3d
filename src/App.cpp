#include "AppImpl.h"

// Marcador "(?)" con tooltip de ayuda. Usar tras el item al que documenta.
// DW.30 V10b: eje dipolar IGRF-14 (marco Tierra), mismo origen que DW.21.
glm::vec3 v10bDipoleAxis() {
    // DW.54-S2: eje IGRF-14 grado 1 en marco Tierra, fuente unica.
    return igrfdip::dipoleAxisEngine2025();
}

// DW.27 V5b: LUT 3D procedural 32^3. Identidad exacta con
// contrast=1, saturation=1, lift=0; sin asset externo (leccion DW.16).
void buildLut3dTexture(GLuint tex, float contrast, float saturation, float lift) {
    constexpr int N = 32;
    float data[N * N * N * 4];
    for (int b = 0; b < N; ++b) {
        for (int g = 0; g < N; ++g) {
            for (int r = 0; r < N; ++r) {
                float c[3] = { (float)r / (N - 1), (float)g / (N - 1), (float)b / (N - 1) };
                for (int k = 0; k < 3; ++k)
                    c[k] = glm::clamp((c[k] - 0.5f) * contrast + 0.5f, 0.0f, 1.0f);
                const float lum = 0.2126f * c[0] + 0.7152f * c[1] + 0.0722f * c[2];
                for (int k = 0; k < 3; ++k) {
                    c[k] = glm::mix(lum, c[k], saturation);
                    c[k] = glm::clamp(c[k] + lift * (1.0f - c[k]), 0.0f, 1.0f);
                }
                float* p = data + ((b * N + g) * N + r) * 4;
                p[0] = c[0]; p[1] = c[1]; p[2] = c[2]; p[3] = 1.0f;
            }
        }
    }
    glBindTexture(GL_TEXTURE_3D, tex);
    glTexImage3D(GL_TEXTURE_3D, 0, GL_RGBA16F, N, N, N, 0, GL_RGBA, GL_FLOAT, data);
    glBindTexture(GL_TEXTURE_3D, 0);
}

// M-irtam-replay-028: cuerpo del worker (HILO SAMPLER, nunca render).
// Resuelve el bracket sobre el indice memoizado (mtime; ante cualquier duda
// full loadCached con heal/prune) y evalua endpoints con memo de TOV.
// Guarda el bracket bajo lock; a fallo conserva la muestra anterior.
bool App::sampleIrtamBracketWorker(int pairKind, double epoch,
                                   long long slot) {
    const char* pA = (pairKind == 0) ? "fof2" : "b0";
    const char* pB = (pairKind == 0) ? "hmf2" : "b1";
    auto& memo = impl->irtamScanMemo_;
    auto& tmemo = impl->irtamTovMemo_;
    // 1. Indice (param, tovEpoch, path): memo por mtime o full scan.
    std::error_code ec;
    const auto curMtime =
        std::filesystem::last_write_time(paths::cacheRoot(), ec);
    bool useMemo = false;
    if (!ec && memo.valid && curMtime == memo.dirMtime &&
        !memo.entries.empty()) {
        useMemo = true;
    }
    if (!useMemo) {
        const irtamccache::ScanResult sc = irtamccache::loadCached(paths::cacheRootString());
        if (sc.buckets.empty()) return false;
        memo.entries.clear();
        for (const auto& bk : sc.buckets) {
            if (bk.tovEpoch <= 0.0) continue;
            memo.entries.push_back({bk.param, bk.tovEpoch, bk.path});
        }
        std::error_code ec2;
        memo.dirMtime = std::filesystem::last_write_time(paths::cacheRoot(), ec2);
        memo.valid = !ec2 && !memo.entries.empty();
        if (!memo.valid) return false;
    }
    std::vector<irtamstate::TovEntry> idx;
    idx.reserve(memo.entries.size());
    for (const auto& e : memo.entries) idx.push_back({e.param, e.tovEpoch});
    const irtamstate::PairBracket pb =
        irtamstate::pairBracketTovs(idx, pA, pB, epoch);
    if (pb.empty) return false;
    // 2. Endpoints (memo TOV o load+parse+eval). t0==t1: un solo juego.
    // P0-4 fix: shared_ptr con copia local antes de la siguiente llamada a
    // store() (la eviccion FIFO ya no invalida endpoints aun sin consumir).
    auto gridFor = [&](const std::string& p,
                       double tov) -> std::shared_ptr<const std::vector<float>> {
        if (auto hit = tmemo.find(p, tov)) return hit;
        std::string path;
        for (const auto& e : memo.entries) {
            if (e.param == p && e.tovEpoch == tov) {
                path = e.path;
                break;
            }
        }
        if (path.empty()) return nullptr;
        std::vector<float> v;
        const double ryear = irtameval::decimalYearForTov(
            pb.clamped ? pb.t0 : epoch);
        if (!evalTovGrid(tov, path, ryear, v)) return nullptr;
        return tmemo.store(p, tov, std::move(v));
    };
    auto a0 = gridFor(pA, pb.t0);
    auto a1 = gridFor(pA, pb.t1);
    auto b0 = gridFor(pB, pb.t0);
    auto b1 = gridFor(pB, pb.t1);
    if (!a0 || !a1 || !b0 || !b1) return false;
    // 3. Handoff corto.
    std::lock_guard<std::mutex> lk(impl->irtamSampleMutex);
    auto& s = impl->irtamSample_;
    auto fill = [](GridData& g, const std::vector<float>& v, double tov) {
        g.width = irtameval::kGridW;
        g.height = irtameval::kGridH;
        g.values = v;
        g.timestamp = tov;
        g.valid = true;
    };
    fill(s.gA0, *a0, pb.t0);
    fill(s.gA1, *a1, pb.t1);
    fill(s.gB0, *b0, pb.t0);
    fill(s.gB1, *b1, pb.t1);
    s.t0 = pb.t0;
    s.t1 = pb.t1;
    s.pairKind = pairKind;
    s.epochSlot = slot;
    s.clamped = pb.clamped;
    s.have = true;
    return true;
}

// M-irtam-replay-028: consumo render-path (wait-free salvo handoff corto).
// Postea peticion idempotente si el slot no esta listo; copia el BRACKET
// (el render interpola por cursor cada frame Ã¢â‚¬â€ simetria TEC).
bool App::consumeIrtamBracket(int pairKind, IrtamBracketView& out) {
    if (!impl->replayMode || impl->replayEpoch <= 0.0) return false;
    const long long slot = (long long)std::floor(impl->replayEpoch / 900.0);
    std::lock_guard<std::mutex> lk(impl->irtamSampleMutex);
    auto& s = impl->irtamSample_;
    auto& q = impl->irtamSampleReq_;
    if (!(s.have && s.pairKind == pairKind && s.epochSlot == slot)) {
        if (!q.pending || q.pairKind != pairKind || q.epochSlot != slot) {
            q.pairKind = pairKind;
            q.epochSlot = slot;
            q.epoch = impl->replayEpoch;
            q.pending = true;
        }
    }
    if (s.have && s.pairKind == pairKind) {
        out.a0 = s.gA0.values;
        out.a1 = s.gA1.values;
        out.b0 = s.gB0.values;
        out.b1 = s.gB1.values;
        out.t0 = s.t0;
        out.t1 = s.t1;
        out.have = true;
        out.clamped = s.clamped;
        return true;
    }
    return false;
}

// M0.1: resize diferido. El callback solo encola el tamaÃƒÂ±o pedido (puede
// dispararse dentro de glfwPollEvents en mitad de un frame); el bucle de
// frames recrea los FBOs con el contexto actual. Los callbacks corren en el
// hilo principal, pero los atÃƒÂ³micos dejan la intenciÃƒÂ³n explÃƒÂ­cita.
std::atomic<int> g_pendingResizeW{0};
std::atomic<int> g_pendingResizeH{0};

void framebufferSizeCallback(GLFWwindow* w, int width, int height) {
    glViewport(0, 0, width, height);
    if (width > 0 && height > 0) {
        g_pendingResizeW.store(width, std::memory_order_relaxed);
        g_pendingResizeH.store(height, std::memory_order_relaxed);
    }
}

static void mouseCallback(GLFWwindow* w, double xpos, double ypos) {
    // handled in processInput
}

App::App() : impl(new Impl) {}
App::~App() {
    if (impl) {
        delete impl;
        impl = nullptr;
    }
}

void App::recreateRenderTargets(int w, int h) {
    winW = w;
    winH = h;
    // destroy() antes de init(): Framebuffer::init genera ids nuevos sin
    // liberar los viejos (evita un leak de texturas/FBO en cada resize).
    impl->sceneFBO.destroy();
    impl->bloomFBO[0].destroy();
    impl->bloomFBO[1].destroy();
    for (int i = 0; i < 3; ++i) impl->bloomMipFBO[i].destroy();
    impl->compFBO.destroy();   // M'-2: con god rays OFF no se usa (coste 0)
    impl->histFBO[0].destroy();
    impl->histFBO[1].destroy();
    if (!impl->sceneFBO.init(w, h, impl->msaaSamples))
        fprintf(stderr, "[App] sceneFBO recreate failed at %dx%d\n", w, h);
    impl->bloomFBO[0].init(w / 2, h / 2);
    impl->bloomFBO[1].init(w / 2, h / 2);
    for (int i = 0; i < 3; ++i) {
        const int div = 4 << i;
        impl->bloomMipFBO[i].init(std::max(1, w / div), std::max(1, h / div));
    }
    impl->compFBO.init(w, h);
    impl->histFBO[0].init(w, h);
    impl->histFBO[1].init(w, h);
    impl->temporalResets++;   // DW.22: resize resetea la historia
    impl->temporalClear = true;
    impl->camera.aspect = (h > 0) ? (float)w / (float)h : 1.0f;
    glViewport(0, 0, w, h);
}

// S-1: volcado PNG+CSV. Corre en el hilo GL tras render(), antes del swap:
// el default framebuffer contiene el frame completo (UI incluida; H la oculta).
// 0 hilos nuevos, 0 red.
void doExportFrame(int mapVariable, const GridData& grid, int w, int h) {
    // Fuente de verdad de los 12: combo "Variable" (misma lista, mismo orden).
    static const char* kVarNames[12] = {"TEC",         "foF2",      "MUF",        "hmF2",
                                        "NmF2",        "LUF",       "FOT",        "Spread-F",
                                        "IRTAM foF2",  "IRTAM hmF2", "IRTAM B0",   "IRTAM B1"};
    if (w <= 0 || h <= 0) return;
    std::vector<unsigned char> px((size_t)w * h * 4);
    glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
    exporter::flipRowsY(px, w, h, 4);
    const std::vector<unsigned char> png = exporter::encodePng(w, h, 4, px.data());
    if (png.empty()) return;
    const std::string pngName = exporter::buildPngName((long long)std::time(nullptr));
    if (FILE* f = fopen(pngName.c_str(), "wb")) {
        fwrite(png.data(), 1, png.size(), f);
        fclose(f);
    }
    const int vi = std::max(0, std::min(11, mapVariable));
    const std::string csv = exporter::gridCsv(kVarNames[vi], grid);
    const std::string csvName = pngName.substr(0, pngName.size() - 4) + ".csv";
    // "wb" tambien para el CSV: en Windows el modo texto traduciria \n->CRLF
    // y la spec exige LF (el contenido ya viene LF-puro de gridCsv).
    if (FILE* c = fopen(csvName.c_str(), "wb")) {
        fputs(csv.c_str(), c);
        fclose(c);
    }
    std::printf("[Export] wrote %s + %s\n", pngName.c_str(), csvName.c_str());
}

void App::applyRelief() {
    float amp = 0.0f;
    if (impl->reliefOn) {
        amp = impl->reliefAmp;
        if (impl->stormSwell) amp *= 1.0f + currentKp() / 6.0f;
    }
    impl->tecLayer.setDisplace(amp);
    impl->shellLayer.setDisplace(amp);
}

void App::applyAltitudes() {
    float f = impl->explodeFactor;
    impl->tecLayer.setAltitude(impl->altKm / 6371.0f * f);
    impl->shellLayer.setAltitude((impl->altKm / 6371.0f + 0.025f) * f);
    impl->auroraLayer.setAltitude(110.0f / 6371.0f * f);
}

void App::updateMainGrid(const GridData& grid) {
    impl->tecLayer.updateFromGrid(grid);
    impl->shellLayer.updateFromGrid(grid);
}

namespace {

// C2b: combinaciones de grupos de CelesTrak que ofrece el panel. Se guarda la
// lista de claves tal cual ("active,stations") para que settings.cfg se lea a
// simple vista y para que anadir un grupo no corra indices.
}  // namespace

float App::currentKp() const {
    auto idx = impl->getIndices();
    if (idx && idx->snap.valid) return idx->snap.kp;
    return 2.0f;
}

// Hilo worker: toda la red (NOAA/GloTEC/Ovation) con instancias LOCALES.
// Jamas toca OpenGL; publica bundles inmutables que el hilo principal aplica.
void App::fetchWorker() {
    GloTecAdapter glo;
    glo.setGridSize(72, 72);
    glo.setStopFlag(&impl->shutdownRequested);  // backfill interrumpible
    SolarIndicesAdapter sidx;
    SolarWindAdapter sw;
    AuroraAdapter au;
    au.setGridSize(72, 72);
    RadioPropagationAdapter rp;
    XrayAdapter xr;
    SdoImageAdapter sdo;   // M11: disco solar (worker-local, patron xr)
    EsaAdapter esa;   // solo mock offline para el TEC
    bool haveTec = false;
    bool haveXray = false;
    double sdoPubT[2] = {-1.0, -1.0};  // M11: ultimo publicado por producto
    int sdoLastWant = -1;  // M11-fix: fuerza republicar al alternar producto
    sdo.init();  // M12/N8
    sdo.setDiskCacheDir("data/cache");  // M12/N3
    // M12/N3: restore instantaneo; el fetch refresca detras (stale-while-revalidate).
    if (sdo.restoreDisk()) {
        for (int p = 0; p < 2; p++) {
            const SdoImage& rim = sdo.getImage((SdoProduct)p);
            if (rim.valid) {
                sdoPubT[p] = rim.timeUtc;
                auto rb = std::make_shared<Impl::SdoBundle>();
                rb->img = rim;
                { std::lock_guard<std::mutex> lk(impl->bundleMutex); impl->sdoB = rb; }
            }
                // M-prov-matrix: fila SDO (restore).
                provstatus::Snapshot ss;
                ss.id = provstatus::PROV_SDO;
                ss.hasData = rim.valid;
                ss.dataEpoch = rim.timeUtc;
                ss.data = rim.valid ? SdoImageAdapter::nameFor((SdoProduct)p) : "";
                ss.error = sdo.getErrorMessage();
                { std::lock_guard<std::mutex> lk(impl->bundleMutex); impl->provBoard[provstatus::PROV_SDO] = ss; }
        }
    }
    bool firstPass = true;

    auto noteDone = [&]() {
        if (firstPass) impl->loadDone.store(impl->loadDone.load() + 1);
    };

    // Un fetch fallido no debe dejar la fila en "off" (indistinguible de
    // "fuente sin usar"): si aun no hay dato, failed con el motivo; si lo hay,
    // se conserva el dato y su edad y solo se anota el error. Un skip/throttle
    // (error vacio) no toca la fila.
    auto publishFailure = [&](provstatus::ProviderId id, const std::string& err) {
        if (err.empty()) return;
        std::lock_guard<std::mutex> lk(impl->bundleMutex);
        provstatus::Snapshot& s = impl->provBoard[id];
        s.id = id;
        s.error = err;
        if (!s.hasData) {
            s.dataEpoch = 0.0;
            s.data.clear();
            s.fetching = false;
        }
    };

    double lastDataPassUtc = -1e18;  // M12/N1: ultimo pase de datos completo
    // M12: carril SDO (N1/D2/D4/N5 + fix2). Publica cambios; silent en steady.
    auto runSdo = [&](double ep) {
        sdo.setVisible(impl->sunVisible.load(std::memory_order_relaxed));   // [P0-5: atomico]
        const int sunProd = impl->sunProduct.load(std::memory_order_relaxed);  // [P0-5: atomico]
        const SdoProduct want = sunProd == 1 ? SdoProduct::A304 : SdoProduct::HMIIF;
        const SdoProduct other = sunProd == 1 ? SdoProduct::HMIIF : SdoProduct::A304;
        const bool switched = (int)want != sdoLastWant;
        sdoLastWant = (int)want;
        if (switched) {
            // N5: linea de conmutacion (el hit es silencioso por diseno).
            const double ageW = ep - sdo.getLastFetchTime(want);
            printf("[Sdo] switch -> %s (cache %.0f s)%s\n", SdoImageAdapter::nameFor(want), ageW,
                   (ageW < 900.0) ? "" : " (stale, refrescando...)");
        }
        const SdoProduct seq[2] = {want, other};
        for (int i = 0; i < 2; i++) {
            // D4: el oculto solo se calienta si caduco (<15 min = skip).
            if (i == 1 && sdo.getImage(seq[1]).valid &&
                ep - sdo.getLastFetchTime(seq[1]) < 900.0)
                continue;
            if (sdo.fetch(seq[i], ep)) {
                const SdoImage& im = sdo.getImage(seq[i]);
                if (im.valid && (im.timeUtc != sdoPubT[(int)seq[i]] ||
                                 (switched && seq[i] == want))) {
                    sdoPubT[(int)seq[i]] = im.timeUtc;
                    auto b = std::make_shared<Impl::SdoBundle>();
                    b->img = im;
                    { std::lock_guard<std::mutex> lk(impl->bundleMutex); impl->sdoB = b; }
                    // M-prov-matrix: fila SDO (fetch).
                    provstatus::Snapshot ss;
                    ss.id = provstatus::PROV_SDO;
                    ss.hasData = im.valid;
                    ss.dataEpoch = im.timeUtc;
                    ss.data = im.valid ? SdoImageAdapter::nameFor(seq[i]) : "";
                    ss.error = sdo.getErrorMessage();
                    { std::lock_guard<std::mutex> lk(impl->bundleMutex); impl->provBoard[provstatus::PROV_SDO] = ss; }
                }
            } else {
                publishFailure(provstatus::PROV_SDO, sdo.getErrorMessage());
            }
        }
    };
    while (!impl->shutdownRequested.load()) {
        double epoch = (double)std::time(nullptr);
        // E3: autosave si la GUI cambio (antes solo se guardaba al salir y un
        // crash perdia los cambios). Como mucho una comprobacion cada 10 s.
        {
            static double lastSettingsCheck = 0.0;
            if (epoch - lastSettingsCheck >= 10.0) {
                lastSettingsCheck = epoch;
                if (serializeSettings() != impl->lastSavedSettings) saveSettings();
            }
        }
        const bool kicked = impl->sdoKick.exchange(false);  // M12/N1
        // N1: kick con datos frescos (<60 s) salta 1-6; primer pase siempre full.
        const bool sdoLane = kicked && !firstPass && (epoch - lastDataPassUtc < 60.0);
        if (firstPass) runSdo(epoch);   // D2: sol primero al arrancar
        if (!sdoLane) {
            // 1) TEC GloTEC primero (es la capa principal; asi aparece en segundos).
            //    Si falla y no hay nada todavia, mock Esa offline marcado simulated.
            {
                static double gloLastAttemptUtc = 0.0;
                static bool gloLastAttemptOk = false;
                bool skip = false;   // backfill en curso: pase sin fetch
                GridData g;
                bool ok;
                long long gloDt = (long long)(epoch - gloLastAttemptUtc);
                if (gloDt >= 0 && (double)gloDt < 600.0) {
                    ok = (gloLastAttemptOk && glo.getGrid().valid);
                } else {
                    // C1b: profundidad minima en el worker (solo huecos
                    // recientes); el backfill largo corre en el hilo de
                    // precarga.
                    // try_lock (no lock): si el backfill lleva el mutex
                    // (minutos: 1 req/s x hasta 432 frames), NO bloqueamos a
                    // solar wind/aurora/Kp Ã¢â‚¬â€ que comparten ESTE hilo. Salto
                    // de pase sin contar intento: el siguiente, ya libre,
                    // reintenta (sin tocar gloLastAttemptUtc).
                    std::unique_lock<std::mutex> dlk(impl->tecDownloadMutex,
                                                     std::try_to_lock);
                    if (!dlk.owns_lock()) {
                        skip = true;
                        ok = glo.getGrid().valid;
                    } else {
                        ok = glo.fetchTEC(epoch, 3);
                        gloLastAttemptOk = ok;
                        gloLastAttemptUtc = epoch;
                    }
                }
                bool sim = false;
                if (ok) {
                    g = glo.getGrid();
                } else if (!skip && !haveTec && !impl->cacheLoaded.load()) {  // M10: con cache real, nada de mock
                    esa.fetchTEC(epoch);
                    g.width = esa.getData().width;
                    g.height = esa.getData().height;
                    g.values = esa.getData().values;
                    g.timestamp = epoch;
                    g.valid = esa.getData().valid;
                    sim = true;
                    // M-prov-matrix: fila ESA (mock offline por diseno).
                    provstatus::Snapshot se;
                    se.id = provstatus::PROV_ESA;
                    se.hasData = esa.getData().valid;
                    se.dataEpoch = esa.getData().valid ? esa.getData().timestamp : 0.0;
                    // M-12a: EsaAdapter::fetchTEC es un mock IRI-like declarado
                    // (no dato medido ni "disk cache"): la matriz no debe decir ok.
                    se.simulated = true;
                    se.data = esa.getData().valid ? "mock (IRI-like)" : "mock (offline)";
                    { std::lock_guard<std::mutex> lk(impl->bundleMutex); impl->provBoard[provstatus::PROV_ESA] = se; }
                }
                if (g.valid) {
                    auto b = std::make_shared<Impl::TecBundle>();
                    b->grid = g;
                    b->simulated = sim;
                    { std::lock_guard<std::mutex> lk(impl->bundleMutex); impl->tec = b; }
                    // M-prov-matrix: fila GloTEC (solo lectura del fetch ya hecho).
                    provstatus::Snapshot st;
                    st.id = provstatus::PROV_TEC;
                    st.hasData = g.valid && !sim;
                    st.dataEpoch = g.timestamp;   // DW.11-C: edad del dato, no del fetch
                    char sdb[32];
                    std::snprintf(sdb, sizeof(sdb), "%dx%d", g.width, g.height);
                    st.data = sdb;
                    st.error = glo.getErrorMessage();
                    { std::lock_guard<std::mutex> lk(impl->bundleMutex); impl->provBoard[provstatus::PROV_TEC] = st; }
                    haveTec = true;
                    if (!sim) impl->liveTecArrived.store(true);
                } else {
                    publishFailure(provstatus::PROV_TEC, glo.getErrorMessage());
                }
            }
            noteDone();

            // 2) Indices (Kp/Dst/F10.7/Ap/SSN).
            const bool idxOk = sidx.fetch(epoch) && sidx.getSnapshot().valid;
            if (idxOk) {
                auto b = std::make_shared<Impl::IndicesBundle>();
                b->snap = sidx.getSnapshot();
                b->kp = sidx.getKpHistory();
                b->dst = sidx.getDstHistory();
                b->f107 = sidx.getF107History();
                b->ssn = sidx.getSsnHistory();
                b->spots = sidx.getSunspots();  // M11: manchas viajan con los indices
                { std::lock_guard<std::mutex> lk(impl->bundleMutex); impl->indices = b; }
                // M-prov-matrix: fila indices (Kp/Dst/F10.7/Ap/SSN).
                provstatus::Snapshot si;
                si.id = provstatus::PROV_INDICES;
                si.hasData = b->snap.valid;
                si.dataEpoch = b->snap.timeUtc;
                si.simulated = b->snap.simulated;
                si.data = si.hasData
                              ? (b->snap.simulated ? ("mock: " + b->snap.error)
                                                   : std::string("5/5 real"))
                              : std::string();
                si.error = b->snap.error;
                { std::lock_guard<std::mutex> lk(impl->bundleMutex); impl->provBoard[provstatus::PROV_INDICES] = si; }
            } else {
                // Sin ningun campo real el adapter cae a mock: la fila lo dice
                // en vez de quedarse en "off" como si nadie la hubiera pedido.
                publishFailure(provstatus::PROV_INDICES, sidx.getSnapshot().error);
            }
            noteDone();

            // 3) Viento solar.
            const bool windOk = sw.fetch(epoch);
            if (windOk && sw.getLatest().valid) {
                auto b = std::make_shared<Impl::WindBundle>();
                b->latest = sw.getLatest();
                b->fullHist = sw.getFullHistory();   // DW.20
                b->bzHist = sw.getBzHistory();
                b->bxHist = sw.getBxHistory();   // lote 5D: polaridad real
                b->simulated = sw.isSimulated();
                b->error = sw.getErrorMessage();
                { std::lock_guard<std::mutex> lk(impl->bundleMutex); impl->wind = b; }
                // M-prov-matrix: fila viento solar.
                provstatus::Snapshot sws;
                sws.id = provstatus::PROV_WIND;
                sws.hasData = b->latest.valid;
                sws.dataEpoch = b->latest.timeUtc;
                sws.simulated = b->simulated;
                sws.data = b->simulated ? "simulated" : "live";
                sws.error = b->error;
                { std::lock_guard<std::mutex> lk(impl->bundleMutex); impl->provBoard[provstatus::PROV_WIND] = sws; }
            } else {
                publishFailure(provstatus::PROV_WIND, sw.getErrorMessage());
            }
            noteDone();

            // 4) Aurora Ovation.
            {
                GridData g;
                std::string err;
                if (au.fetchAurora(epoch)) {
                    g = au.getGrid();
                } else {
                    err = au.getErrorMessage();
                }
                if (g.valid || !err.empty()) {
                    auto b = std::make_shared<Impl::AuroraBundle>();
                    b->grid = g;
                    b->error = err;
                    { std::lock_guard<std::mutex> lk(impl->bundleMutex); impl->auroraB = b; }
                    // M-prov-matrix: fila aurora Ovation.
                    provstatus::Snapshot sa;
                    sa.id = provstatus::PROV_AURORA;
                    sa.hasData = g.valid;
                    sa.dataEpoch = g.valid ? g.timestamp : 0.0;
                    sa.simulated = au.isSimulated();
                    if (g.valid) {
                        char sab[32];
                        std::snprintf(sab, sizeof(sab), "%dx%d", g.width, g.height);
                        sa.data = sab;
                    }
                    sa.error = err;
                    { std::lock_guard<std::mutex> lk(impl->bundleMutex); impl->provBoard[provstatus::PROV_AURORA] = sa; }
                }
            }
            noteDone();

            // 5) Propagacion HF (usa muestras GIRO thread-safe).
            {
                // M4R-A: en kc2g-fallback la mediana MUF/foF2 del panel HF viene
                // del batch kc2g (panel window <=24 h); si no, GIRO como siempre.
                auto samples = (impl->ionSourceMode.load() == Impl::SRC_KC2G_FALLBACK)
                    ? impl->kc2g.copySamples()
                    : impl->giro.copySamples();
                // M7 (plan 10): el LUF global reacciona al flare X-ray. rp.fetch
                // corre ANTES que xr.fetch() del mismo pase, asi que recibe el
                // flujo del bundle del pase anterior (xr persiste entre pases de
                // 300 s; stale <= 5 min, irrelevante para fulguraciones Ã¢â‚¬â€ sello).
                float xrFlux = (xr.getLatest().valid ? xr.getLatest().flux : 0.0f);
                rp.fetch(epoch, samples, xrFlux);
                const bool hfOk = rp.getLatest().valid;
                if (hfOk && (rp.usedGiroReal() || !impl->getRadio())) {
                    auto b = std::make_shared<Impl::RadioBundle>();
                    b->latest = rp.getLatest();
                    b->aeHist = rp.getAeHistory();
                    b->s4Hist = rp.getS4History();
                    b->simulated = rp.isSimulated();
                    b->usedGiro = rp.usedGiroReal();
                    b->error = rp.getErrorMessage();
                    { std::lock_guard<std::mutex> lk(impl->bundleMutex); impl->radio = b; }
                }
                // M-prov-matrix: fila Kp/HF. Se publica con el resultado del
                // fetch aunque la capa de radio no consuma el bundle: la
                // matriz mide la fuente, no el panel abierto.
                if (hfOk) {
                    provstatus::Snapshot sr;
                    sr.id = provstatus::PROV_KPHF;
                    sr.hasData = true;
                    sr.dataEpoch = rp.getLatest().timeUtc;
                    sr.simulated = rp.isSimulated();
                    sr.data = rp.usedGiroReal() ? "GIRO real" : "model";
                    sr.error = rp.getErrorMessage();
                    { std::lock_guard<std::mutex> lk(impl->bundleMutex); impl->provBoard[provstatus::PROV_KPHF] = sr; }
                } else {
                    publishFailure(provstatus::PROV_KPHF, rp.getErrorMessage());
                }
            }
            noteDone();

            // 6) Rayos X GOES (capa D / fulguraciones).
            {
                bool real = xr.fetch(epoch);
                if (xr.getLatest().valid && (real || !haveXray)) {
                    auto b = std::make_shared<Impl::XrayBundle>();
                    b->latest = xr.getLatest();
                    { std::lock_guard<std::mutex> lk(impl->bundleMutex); impl->xray = b; }
                    // M-prov-matrix: fila GOES X-ray.
                    provstatus::Snapshot sx;
                    sx.id = provstatus::PROV_XRAY;
                    sx.hasData = b->latest.valid;
                    sx.dataEpoch = b->latest.timeUtc;
                    sx.simulated = xr.isSimulated();
                    sx.data = b->latest.valid ? "GOES" : "";
                    sx.error = xr.getErrorMessage();
                    { std::lock_guard<std::mutex> lk(impl->bundleMutex); impl->provBoard[provstatus::PROV_XRAY] = sx; }
                    haveXray = true;
                } else if (!real) {
                    publishFailure(provstatus::PROV_XRAY, xr.getErrorMessage());
                }
            }
            noteDone();

            lastDataPassUtc = epoch;
            if (!firstPass) runSdo(epoch);   // regimen: tras datos
        } else {
            runSdo(epoch);                   // N1: solo SDO tras kick fresco
        }
        noteDone();

        if (firstPass) {
            firstPass = false;
            impl->initialLoadDone.store(true);
            printf("[App] Initial fetch pass done\n");
        }

        // Espera interrumpible 300 s con granularidad 100 ms (D3: kick en <=0.1 s).
        for (int i = 0; i < 3000 && !impl->shutdownRequested.load() && !impl->sdoKick.load(); i++)
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        // (el flag se consume al arrancar el pase: exchange en cabecera)
    }
}

// Aplica en el hilo principal los bundles frescos del worker (llamadas GL
// y UI van aqui; el worker nunca toca OpenGL).
// S-5: evaluacion del motor de alertas sobre los ultimos publicados (una
// evaluacion por publicacion; sin red/hilos nuevos; lo ausente deshabilita).
static void evalAlertRules(alerts::Engine& eng,
                           bool kpOk, float kp, double kpT,
                           bool bzOk, float bz, double bzT,
                           bool xOk, char xCls, double xT,
                           bool mufOk, float muf, double mufT) {
    alerts::Input in;
    in.kpOk = kpOk;
    in.kp = kp;
    in.bzOk = bzOk;
    in.bz = bz;
    in.xrayOk = xOk;
    in.xrayClass = xCls;
    in.mufOk = mufOk;
    in.muf = muf;
    double utc = 0.0;
    if (mufOk) utc = mufT;
    else if (xOk) utc = xT;
    else if (bzOk) utc = bzT;
    else if (kpOk) utc = kpT;
    if (utc <= 0.0) return;
    in.utc = utc;
    eng.evaluate(in);
}

void App::volumeWorker() {
    // DW.52-S10: construccion del volumen fuera del hilo de render.
    for (;;) {
        VolumeBuildKey key;
        std::vector<StationSample> samples;
        glm::vec3 sd(1.0f, 0.0f, 0.0f);
        double ep = 0.0, f107 = 120.0, flare = 1.0;
        {
            std::unique_lock<std::mutex> lk(impl->volMutex);
            impl->volCv.wait(lk, [this] { return impl->volStop || impl->volPending; });
            if (impl->volStop) return;
            key = impl->volKey;
            samples = impl->volSamples;
            sd = impl->volSun;
            ep = impl->volEpoch;
            f107 = impl->volF107;
            flare = impl->volFlare;
            impl->volPending = false;
        }
        auto profs = interpLayerProfiles(samples, 72, 72, sd, ep, f107);
        applyDayNight(profs, 72, 72, sd.x, sd.y, sd.z);
        auto build = std::make_shared<VolumeBuild>();
        build->vol = buildDensityVolume(profs, 72, 72, 60, 60.0f, 700.0f,
                                        sd.x, sd.y, sd.z, flare);
        build->vol.timestamp = ep;
        build->pk = extractPeakGrids(build->vol);
        build->tecModel.width = build->flatH.width = build->vol.lonRes;
        build->tecModel.height = build->flatH.height = build->vol.latRes;
        build->tecModel.values.reserve((size_t)build->vol.lonRes * build->vol.latRes);
        build->flatH.values.reserve((size_t)build->vol.lonRes * build->vol.latRes);
        for (int la = 0; la < build->vol.latRes; ++la)
            for (int lo = 0; lo < build->vol.lonRes; ++lo) {
                const LayerProfile& lp = profs[(size_t)la * build->vol.lonRes + lo];
                const double addTec = (lp.hasF2 && lp.NmF2 > 0.0f)
                    ? topside::topsideTecSegment((double)lp.NmF2,
                          (double)lp.hmF2, 700.0, topside::kTopKm,
                          20.0, topside::kH0)
                    : 0.0;
                build->tecModel.values.push_back(
                    (float)(integrateTEC(build->vol, la, lo) + addTec));
                build->flatH.values.push_back(300.0f);
            }
        build->tecModel.valid = build->flatH.valid = build->vol.valid;
        build->tecModel.timestamp = build->flatH.timestamp = build->vol.timestamp;
        {
            std::lock_guard<std::mutex> lk(impl->volMutex);
            impl->volPublished = build;
        }
    }
}

void App::consumeBundles() {
    auto pIx = impl->lastIndices;
    auto pW = impl->lastWind;
    auto pRp = impl->lastRadio;
    auto pXr = impl->lastXray;
    auto t = impl->getTec();
    if (t && t != impl->lastTec) {
        impl->lastTec = t;
        ++impl->watchBundles;
        if (t->grid.valid) {
            pushHistoryFrame(t->grid, t->grid.timestamp, t->simulated);
            // DW.44: acotar la reconstruccion de volumen a 1/60 s. El TEC
            // vivo llega cada 5 min; el exceso de bundles de la preload
            // no debe reconstruir el volumen en el hilo de render.
            static double d44LastVol = -1.0;
            const double d44Now = glfwGetTime();
            if (!impl->replayMode &&
                (d44LastVol < 0.0 || d44Now - d44LastVol > 60.0)) {
                updateMainGrid(t->grid);
                d44LastVol = d44Now;
            }
        }
    }
    auto ix = impl->getIndices();
    if (ix && ix != impl->lastIndices) {
        impl->lastIndices = ix;
        ++impl->watchBundles;
        applyRelief();   // Kp nuevo -> storm swell actualizado
    }
    auto w = impl->getWind();
    if (w && w != impl->lastWind) {
        impl->lastWind = w;
        ++impl->watchBundles;
        if (w->latest.valid)
            impl->solarWindLayer.updateArrowData(w->latest.speed, w->latest.bz,
                                                 w->latest.density,
                                                 impl->sunDirection, impl->swArrowMode);
    }
    auto au = impl->getAurora();
    if (au && au != impl->lastAurora) {
        impl->lastAurora = au;
        ++impl->watchBundles;
        if (au->grid.valid) impl->auroraLayer.updateFromGrid(au->grid);
        // DW.44: ~971 cortinas tardan ~50ms; Ovation se actualiza cada
        // 30-90 min, asi que 60s de acotacion no pierde dato operativo.
        static double d44LastCurtain = -1.0;
        const double d44NowC = glfwGetTime();
        if (!au->grid.valid) {
            // A2: dato inv?lido => limpiar curtains stale (sin throttle).
            impl->auroraCurtains.updateFromGrid(au->grid);
            d44LastCurtain = d44NowC;
        } else if (d44LastCurtain < 0.0 || d44NowC - d44LastCurtain > 60.0) {
            impl->auroraCurtains.updateFromGrid(au->grid);
            d44LastCurtain = d44NowC;
        }
    }
    auto rp = impl->getRadio();
    if (rp && rp != impl->lastRadio) {
        impl->lastRadio = rp;
        ++impl->watchBundles;
    }
    auto xr = impl->getXray();
    if (xr && xr != impl->lastXray) {
        impl->lastXray = xr;
        ++impl->watchBundles;
    }
    // S-5: una evaluacion si alguno de los 4 bundles vigilados se publico.
    if (impl->lastIndices != pIx || impl->lastWind != pW ||
        impl->lastRadio != pRp || impl->lastXray != pXr) {
        const bool kpOk = impl->lastIndices && impl->lastIndices->snap.valid;
        const bool bzOk = impl->lastWind && impl->lastWind->latest.valid;
        const bool xOk = impl->lastXray && impl->lastXray->latest.valid;
        const bool mufOk = impl->lastRadio && impl->lastRadio->latest.valid;
        evalAlertRules(
            impl->alerts_,
            kpOk, kpOk ? impl->lastIndices->snap.kp : 0.0f,
            kpOk ? impl->lastIndices->snap.timeUtc : 0.0,
            bzOk, bzOk ? impl->lastWind->latest.bz : 0.0f,
            bzOk ? impl->lastWind->latest.timeUtc : 0.0,
            xOk, xOk ? impl->lastXray->latest.fclass : 'A',
            xOk ? impl->lastXray->latest.timeUtc : 0.0,
            mufOk, mufOk ? impl->lastRadio->latest.muf : 0.0f,
            mufOk ? impl->lastRadio->latest.timeUtc : 0.0);
    }
    auto sd = impl->getSdo();
    if (sd && sd != impl->lastSdo) {
        impl->lastSdo = sd;
        ++impl->watchBundles;
        const int p = sd->img.product;
        if (p >= 0 && p <= 1 && sd->img.timeUtc != impl->sunUpTime[p])
            uploadSunTexture(sd->img);  // D1: ambas texturas (toggle = 1 frame)
    }
}

// Cortina vertical muestreada de lastVolume. Fuentes:
//   0 = A pineada -> B hover (estaciones); 1 = A/B manual; 2 = punto fijo Ã‚Â±2Ã‚Â°.
void App::rebuildSlice(bool force) {
    glm::vec3 da(0), db(0);
    std::string na, nb;
    char coord[48];
    if (impl->sliceSrc == 1) {
        da = densityDir(impl->sliceLatA, impl->sliceLonA);
        db = densityDir(impl->sliceLatB, impl->sliceLonB);
        snprintf(coord, sizeof(coord), "%.1f,%.0f", (double)impl->sliceLatA, (double)impl->sliceLonA);
        na = coord;
        snprintf(coord, sizeof(coord), "%.1f,%.0f", (double)impl->sliceLatB, (double)impl->sliceLonB);
        nb = coord;
    } else if (impl->sliceSrc == 2) {
        da = densityDir(impl->sliceLatA, impl->sliceLonA - 2.0f);
        db = densityDir(impl->sliceLatA, impl->sliceLonA + 2.0f);
        snprintf(coord, sizeof(coord), "%.1f,%.0f", (double)impl->sliceLatA, (double)impl->sliceLonA);
        na = nb = coord;
    } else {
        const StationPoint* A = nullptr;
        const StationPoint* B = nullptr;
        int n = impl->ionosondeLayer.getStationCount();
        if (!impl->pinnedCode.empty()) {
            for (int i = 0; i < n; i++) {
                const StationPoint* c = impl->ionosondeLayer.getSample(i);
                if (c && c->code == impl->pinnedCode) { A = c; break; }
            }
        }
        if (impl->hoveredStation >= 0 && impl->hoveredStation < n)
            B = impl->ionosondeLayer.getSample(impl->hoveredStation);
        if (!A || !B || A->code == B->code) return;
        if (!force && A->code == impl->sliceA && B->code == impl->sliceB) return;
        na = A->code; nb = B->code;
        da = densityDir(A->latDeg, A->lonDeg);
        db = densityDir(B->latDeg, B->lonDeg);
    }
    if (!impl->lastVolume.valid) return;
    if (!force && na == impl->sliceA && nb == impl->sliceB) return;
    impl->sliceA = na;
    impl->sliceB = nb;
    std::vector<float> vals((size_t)SliceLayer::SEG * SliceLayer::LVL);
    float peak = 0.0f;
    float dot = glm::clamp(glm::dot(da, db), -1.0f, 1.0f);
    float omega = acosf(dot);
    bool useSlerp = omega > 1e-4f && omega < 3.14159265f - 1e-4f;
    const float kPi = 3.14159265f;
    const float sAltMin = impl->lastVolume.altMinKm;
    const float sAltMax = impl->lastVolume.altMaxKm;
    for (int j = 0; j < SliceLayer::LVL; j++) {
        float f = (float)j / (float)(SliceLayer::LVL - 1);
        float altKm = sAltMin + (sAltMax - sAltMin) * powf(f, 1.5f);
        for (int i = 0; i < SliceLayer::SEG; i++) {
            float s = (float)i / (float)(SliceLayer::SEG - 1);
            glm::vec3 dir = useSlerp
                ? (da * sinf((1.0f - s) * omega) + db * sinf(s * omega)) / sinf(omega)
                : glm::normalize(da * (1.0f - s) + db * s);
            float lat = asinf(glm::clamp(dir.y, -1.0f, 1.0f)) * 180.0f / kPi;
            float lon = (kPi - atan2f(dir.z, dir.x)) * 180.0f / kPi;
            if (lon > 180.0f) lon -= 360.0f;
            if (lon < -180.0f) lon += 360.0f;
            float v = sampleVolume(impl->lastVolume, lat, lon, altKm);
            vals[(size_t)j * SliceLayer::SEG + i] = v;
            if (v > peak) peak = v;
        }
    }
    impl->sliceLayer.updateSlice(da, db, vals, "viridis", sAltMin, sAltMax);
    impl->slicePeakLog = 8.0f + 4.5f * peak;  // misma normalizacion que el volumen
}

// M10: restaura anillo + bundle actual desde cache/ (init, pre-worker).
// Solo dato real (el writer jamas cachea simulated); >maxAge puebla
// replay pero no current. Badge "cache" hasta que llegue live.
void App::restoreTecCache() {
    if (!impl->tecCacheEnabled.load(std::memory_order_relaxed)) return;   // [P0-5]
    teccache::ScanResult scan = teccache::loadCached(paths::cacheRootString());
    if (scan.frames.empty()) return;
    {
        std::lock_guard<std::mutex> lk(impl->tecHistMutex);
        for (const auto& f : scan.frames) {
            GridData g;
            g.width = f.w;
            g.height = f.h;
            g.values = f.v;
            g.timestamp = f.epoch;
            g.valid = true;
            impl->tecHist.push_back(g);  // scan ordenado asc
        }
        while (impl->tecHist.size() > (std::size_t)teccache::kCapFrames) impl->tecHist.erase(impl->tecHist.begin());   // TEC-ext 034: cap 432 = 72 h @ 10 min
    }
    const double newest = scan.frames.back().epoch;
    const double now = (double)std::time(nullptr);
    impl->cacheNewestEpoch.store(newest);
    impl->cacheRestored.store((int)scan.frames.size());
    impl->cacheLoaded.store(true);
    if (teccache::isFresh(newest, now, impl->tecCacheMaxAgeH)) {
        auto b = std::make_shared<Impl::TecBundle>();
        b->grid.width = scan.frames.back().w;
        b->grid.height = scan.frames.back().h;
        b->grid.values = scan.frames.back().v;
        b->grid.timestamp = newest;
        b->grid.valid = true;
        b->simulated = false;
        b->fromCache = true;
        { std::lock_guard<std::mutex> lk(impl->bundleMutex); impl->tec = b; }
        provstatus::Snapshot st;   // DW.11-A: fila GloTEC desde cache fresca
        st.id = provstatus::PROV_TEC;
        st.hasData = true;
        st.dataEpoch = newest;
        char sdb[32];
        std::snprintf(sdb, sizeof(sdb), "%dx%d", b->grid.width, b->grid.height);
        st.data = sdb;
        st.error = "cache";
        { std::lock_guard<std::mutex> lk(impl->bundleMutex); impl->provBoard[provstatus::PROV_TEC] = st; }
    }
    char cbuf[16] = "--:--";
    { std::time_t tt = (std::time_t)newest; std::tm gg;
#ifdef _WIN32
      gmtime_s(&gg, &tt);
#else
      gmtime_r(&tt, &gg);
#endif
      strftime(cbuf, sizeof(cbuf), "%H:%M", &gg); }
    printf("[App] TEC cache: %d restored, newest %s UTC (pruned %d, dropped %d)\n",
           (int)scan.frames.size(), cbuf, scan.pruned, scan.dropped);
}

// FASE B (P2): restaura historia kc2g desde cache/ (init, pre-worker).
// El barrido KCC1 re-acumula por epoch ascendente (dedup: idempotente).
// Sin cache: freeze honesto FASE A (primera sesion de fallback sin historia).
void App::restoreKc2gCache() {
    const double now = (double)std::time(nullptr);
    const int n = impl->kc2g.restoreFromCache(paths::cacheRootString(), now);
    if (n <= 0) return;
    int nSt = 0;
    double t0 = 0.0, t1 = 0.0;
    if (!impl->kc2g.historyStats(nSt, t0, t1) || nSt <= 0) return;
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
    printf("[kc2g] cache: %d batches restored, %d st with history, range [%s..%s UTC]\n",
           n, nSt, c0, c1);
}

void App::pushHistoryFrame(const GridData& grid, double ts, bool simulated) {
    if (!grid.valid || grid.values.empty()) return;
    // DW.38: la E/S de disco NO puede ocurrir bajo tecHistMutex. El preload
    // de arranque (hasta 90,8 MB) mantenia el mutex mientras escribia cada
    // frame y el hilo de render se bloqueaba en consumeBundles(). Ahora el
    // mutex solo Cubre la memoria; save/remove se hacen fuera.
    bool doSave = teccache::shouldCacheFrame(grid.valid, simulated,
                                             impl->tecCacheEnabled.load(std::memory_order_relaxed));  // [P0-5]
    bool doRemove = false;
    double dropTs = 0.0;
    {
        std::lock_guard<std::mutex> lk(impl->tecHistMutex);
        for (const auto& e : impl->tecHist) {
            if (fabs(e.timestamp - ts) < 240.0) return;  // dedup ~4 min
        }
        GridData fr = grid;
        fr.timestamp = ts;
        size_t pos = 0;
        while (pos < impl->tecHist.size() && impl->tecHist[pos].timestamp < ts) pos++;
        impl->tecHist.insert(impl->tecHist.begin() + pos, fr);
        if (impl->tecHist.size() > (std::size_t)teccache::kCapFrames) {
            dropTs = impl->tecHist.begin()->timestamp;
            impl->tecHist.erase(impl->tecHist.begin());
            doRemove = true;
        }   // TEC-ext 034: cap 432 = 72 h @ 10 min
    }
    // Fuera del mutex: mismo archivo, mismo orden logico (guardar antes de
    // borrar el mas viejo), solo sin bloquear al render.
    if (doSave) {
        teccache::Frame f;
        f.epoch = ts;
        f.w = grid.width;
        f.h = grid.height;
        f.v = grid.values;
        teccache::saveFrame(paths::cacheRootString(), f);
    }
    if (doRemove) teccache::removeFrame(paths::cacheRootString(), dropTs);
}

// M11: subida GL de la imagen SDO (render thread, patron Earth.cpp:14-31
// adaptado: GL_RGB8 Ã¢â‚¬â€ JPG sin alpha Ã¢â‚¬â€ LINEAR + CLAMP, sin mipmaps).
void App::uploadSunTexture(const SdoImage& im) {
    const int p = im.product;
    if (p < 0 || p > 1 || im.rgb.empty() || im.w <= 0 || im.h <= 0) return;
    if (impl->sunTex[p] == 0) glGenTextures(1, &impl->sunTex[p]);
    glBindTexture(GL_TEXTURE_2D, impl->sunTex[p]);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, im.w, im.h, 0, GL_RGB, GL_UNSIGNED_BYTE, im.rgb.data());
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    impl->sunTexW[p] = im.w;
    impl->sunTexH[p] = im.h;
    impl->sunImgTime[p] = im.timeUtc;
}

// M11: ventana Sun (disco SDO + ARs). Primera imagen en la UI del motor.
void App::drawSunPanel() {
    if (!impl->sunVisible.load(std::memory_order_relaxed)) return;
    SunPanelInput in;
    // P0-5: staging locales (hilo main) para los punteros crudos de ImGui;
    // se sincronizan con los atomicos antes/despuÃƒÂ©s del draw.
    int sunProductStaging = impl->sunProduct.load(std::memory_order_relaxed);
    bool sunVisibleStaging = impl->sunVisible.load(std::memory_order_relaxed);
    const int dp = sunProductStaging >= 0 && sunProductStaging <= 1 ? sunProductStaging : 0;
    in.texId = impl->sunTex[dp];
    auto ix = impl->getIndices();
    in.spots = ix ? &ix->spots : nullptr;
    in.utc = (double)std::time(nullptr);
    in.pProduct = &sunProductStaging;
    in.pKick = &impl->sdoKick;
    in.pVisible = &sunVisibleStaging;
    const bool a304 = sunProductStaging == 1;
    in.prodName = a304 ? "SDO - AIA 304 (cromosfera)" : "SDO - HMI (fotosfera)";
    in.prodTag = a304 ? "A304" : "HMIIF";
    char tbuf[16] = "--:--";
    if (impl->sunImgTime[dp] > 0.0) {
        std::time_t tt = (std::time_t)impl->sunImgTime[dp];
        std::tm gg;
#ifdef _WIN32
        gmtime_s(&gg, &tt);
#else
        gmtime_r(&tt, &gg);
#endif
        strftime(tbuf, sizeof(tbuf), "%H:%M", &gg);
    }
    in.imgTime = tbuf;
    char xbuf[16] = "--";
    auto xB = impl->getXray();
    if (xB && xB->latest.valid)
        snprintf(xbuf, sizeof(xbuf), "%c%.1f", xB->latest.fclass, (double)xB->latest.fsub);
    in.xrayText = xbuf;
    impl->sunPanel.draw(in, impl->sunGeom);
    // P0-5: publicar cambios de staging (X de ventana / click producto) al
    // atomico backing compartido con fetchWorker.
    impl->sunVisible.store(sunVisibleStaging, std::memory_order_relaxed);
    impl->sunProduct.store(sunProductStaging, std::memory_order_relaxed);
}

// Lote 3: panel Geospace. Reune los snapshots reales de las tres capas
// externas (WSPRnet, ENLIL, avisos NWS) y los resume. No inventa nada: si un
// adaptador aun no ha respondido, el panel muestra su nota de estado.
void App::drawGeospacePanel() {
    if (!impl->geoPanelOpen) return;
    const double nowUtc = (double)std::time(nullptr);

    GeospacePanelInput in;
    in.wspr = &impl->wsprSnap;
    in.cme = &impl->cmeSnap;
    in.storm = &impl->stormSnap;
    in.flares = &impl->flareSnap;
    in.rbe = &impl->rbeSnap;   // Lote 5C
    in.utc = nowUtc;
    in.wsprFetching = impl->wsprAdapter.isFetching();
    in.cmeFetching = impl->cmeAdapter.isFetching();
    in.stormFetching = impl->stormAdapter.isFetching();
    in.flaresFetching = impl->flareAdapter.isFetching();
    in.rbeFetching = impl->rbeAdapter.isFetching();
    if (impl->cmeSnap.hasEvent) {
        const CmeEvent& ev = impl->cmeSnap.event;
        in.cmeProgress = CmeAdapter::cmeProgress(ev.startUtc, ev.arrivalUtc, nowUtc);
        // frontRadius() es funcion pura del progreso (compresion declarada):
        // se sincroniza aunque la capa este oculta, para que el panel diga el
        // radio que se dibujaria al encenderla.
        impl->cme.setProgress(in.cmeProgress);
        in.cmeFrontR = impl->cme.frontRadius();
    }
    in.pWsprVisible = &impl->wsprVisible;
    in.pCmeVisible = &impl->cmeVisible;
    in.pStormVisible = &impl->whistlerVisible;
    in.pVisible = &impl->geoPanelOpen;
    impl->geoPanel.draw(in, impl->geoGeom);
}

// Lote 4B: ventana "Solar imagery". El panel sube sus propias texturas y no
// toca el estado GL global; App solo le pasa el adaptador y el kick.
void App::drawSolarImagesPanel() {
    if (!impl->solarPanelOpen) return;
    SolarImagesInput in;
    in.adapter = &impl->solImages;
    in.utc = (double)std::time(nullptr);
    in.pKick = &impl->solKick;
    in.pVisible = &impl->solarPanelOpen;
    impl->solarPanel.draw(in, impl->solGeom);
}

// Lote 5D: ventana "Parker spiral". Solo lee lo que el worker ya descargo
// (viento solar + Bx); no pide red. El panel dibuja un esquema 2D cenital
// porque 1 AU no cabe en la vista 3D en radios terrestres.
void App::drawParkerPanel() {
    if (!impl->parkerPanelOpen) return;
    ParkerPanelInput in;
    const bool windOk = impl->lastWind && impl->lastWind->latest.valid;
    if (windOk) {
        in.speedKms = impl->lastWind->latest.speed;
        in.bxNt = impl->lastWind->latest.bx;
        in.hasBx = impl->lastWind->latest.hasBx;
        in.hasWind = in.speedKms > 0.0f;
    }
    // Conversion a la serie del modulo puro (misma ventana de 24 h que Bz).
    // Se reutiliza el buffer entre frames para no asignar por frame.
    static std::vector<parker::BxSample> bxSeries;
    bxSeries.clear();
    if (impl->lastWind && !impl->lastWind->bxHist.empty()) {
        bxSeries.reserve(impl->lastWind->bxHist.size());
        for (const auto& h : impl->lastWind->bxHist)
            bxSeries.push_back({h.timeUtc, h.value});
    }
    in.bxHistory = &bxSeries;
    in.utc = (double)std::time(nullptr);
    in.pVisible = &impl->parkerPanelOpen;
    impl->parkerPanel.draw(in, impl->parkGeom);
}

// Lote 5B: ventana Voyager. El panel solo lee (getSnapshot devuelve copia) y
// el Refresh adelanta el siguiente fetch. Nada de esto toca la escena 3D.
void App::drawVoyagerPanel() {
    if (!impl->voyagerPanelOpen) return;
    VoyagerPanelInput in;
    in.adapter = &impl->voyagerAdapter;
    in.utc = (double)std::time(nullptr);
    in.pKick = &impl->voyagerKick;
    in.pVisible = &impl->voyagerPanelOpen;
    impl->voyagerPanel.draw(in, impl->voyagerGeom);
}

void App::applyColorLayer() {    // 0 = TEC (GloTEC real). 1-4 = GIRO. 5-7 = derivados Radio. 8-9 = IRTAM retrospectivo (P4: sin dato no se dibuja).
    // Si hay override manual se respeta; si no, automatico por variable.
    static const char* CM_NAMES[4] = { "viridis", "inferno", "plasma", "turbo" };
    static const int VAR_AUTO_CM[12] = { 0, 2, 1, 3, 3, 2, 1, 3, 2, 3, 1, 2 };  // ... + IRTAM foF2=plasma, hmF2=turbo (espejo GIRO) + IRTAM B0=inferno, B1=plasma

    // M4R-A: fuente viva por modo (kc2g-fallback -> fusion cacheada;
    // misma cache/estampado que usa update() Ã¢â‚¬â€ lambda dentro del metodo
    // porque App::Impl es private para funciones libres).
    const std::vector<StationSample>& gsSrc = [&]() -> const std::vector<StationSample>& {
        if (impl->ionSourceMode.load() != Impl::SRC_KC2G_FALLBACK)
            return impl->giro.getSamples();
        Kc2gAdapter::Kc2gStatus ks = impl->kc2g.getStatus();
        if (ks.lastOkUtc != impl->kc2gMergedStamp) {
            impl->kc2gMerged = mergeKc2g(impl->giro.getSamples(), impl->kc2g.copySamples());
            impl->kc2gMergedStamp = ks.lastOkUtc;
        }
        return impl->kc2gMerged;
    }();

    if (impl->mapVariable == 0) {
        impl->tecLayer.setDisplaceCentered(false);
        impl->shellLayer.setDisplaceCentered(false);
        impl->tecLayer.clearRange();
        if (auto t = impl->getTec()) {
            if (t->grid.valid) updateMainGrid(t->grid);
        }
    } else if (impl->mapVariable >= 1 && impl->mapVariable <= 4) {
        int var = impl->mapVariable - 1;   // 0=foF2,1=MUF,2=hmF2,3=NmF2
        const double s4ep = (impl->replayMode && impl->replayEpoch > 0.0)
            ? impl->replayEpoch : (double)std::time(nullptr);
        float s4f = 120.0f;
        auto s4idx = impl->getIndices();
        if (s4idx) s4f = (double)s4idx->snap.f107;
        GridData g = s4OperativeGrid(gsSrc, var, 72, 72, s4ep, s4f);   // M4R-A
        if (!g.valid) return;
        bool centered = (var == 2);   // hmF2: relieve de alturas reales
        impl->tecLayer.setDisplaceCentered(centered);
        impl->shellLayer.setDisplaceCentered(centered);
        impl->tecLayer.clearRange();
        updateMainGrid(g);
    } else if (impl->mapVariable >= 5 && impl->mapVariable <= 7) {
        impl->tecLayer.setDisplaceCentered(false);
        impl->shellLayer.setDisplaceCentered(false);
        float kpProxy = currentKp();
        double epoch = (impl->replayMode && impl->replayEpoch > 0.0) ? impl->replayEpoch
                       : (double)std::time(nullptr);  // derive*() espera Unix UTC
        int var = impl->mapVariable - 5;   // 0=LUF,1=FOT,2=Spread-F
        // M7 (plan 10): flujo X-ray del ultimo bundle para el termino SID.
        float xrFlux = (impl->lastXray && impl->lastXray->latest.valid)
            ? impl->lastXray->latest.flux : 0.0f;
        GridData g = radioInterpGrid(gsSrc, var, 72, 72, epoch, kpProxy, xrFlux);   // M4R-A
        if (!g.valid) return;
        if (var == 2) impl->tecLayer.setRange(0.0f, 100.0f);  // Spread-F % fijo
        else impl->tecLayer.clearRange();
        updateMainGrid(g);
        if (var != 2) { /* rango auto para LUF/FOT */ }
    } else if (impl->mapVariable == 8 || impl->mapVariable == 9) {
        // M-IRTAM-F2 (P4, F2-R2 cond. 1): el draw path EXIGE valid. P4 publica
        // valid=false siempre -> la capa esta AUSENTE (return sin dibujar).
        // P1b rellenara grids 46x45 + valid=true (flip aditivo).
        // M-irtam-replay-A: en replay se dibuja la muestra al epoch.
        // M-irtam-replay-024 (ruling R2 PERF): consume del worker, jamas
        // muestrea en caliente (render-path wait-free).
        if (impl->replayMode && impl->replayEpoch > 0.0) {
            IrtamBracketView v;
            if (!consumeIrtamBracket(0, v)) return;
            const std::vector<float>& v0 =
                (impl->mapVariable == 8) ? v.a0 : v.b0;
            const std::vector<float>& v1 =
                (impl->mapVariable == 8) ? v.a1 : v.b1;
            GridData g = lerpBracketGrid(v0, v1, v.t0, v.t1,
                                         impl->replayEpoch);
            if (!g.valid) return;
            const bool centered = (impl->mapVariable == 9);
            impl->tecLayer.setDisplaceCentered(centered);
            impl->shellLayer.setDisplaceCentered(centered);
            impl->tecLayer.clearRange();
            updateMainGrid(g);
            return;
        }
        auto b = impl->getIrtam();
        if (!b || !b->valid) return;
        const bool centered = (impl->mapVariable == 9);  // IRTAM hmF2: relieve real
        impl->tecLayer.setDisplaceCentered(centered);
        impl->shellLayer.setDisplaceCentered(centered);
        impl->tecLayer.clearRange();
        updateMainGrid(impl->mapVariable == 8 ? b->foF2 : b->hmF2);
    } else if (impl->mapVariable == 10 || impl->mapVariable == 11) {
        // F2-B0B1-R1 Q3: capas B0/B1 (valid lo gobierna F/H (Q1); el par
        // propio ausente = capa ausente, jamas ceros). B0: clamp a 0 SOLO
        // en color (dato crudo intacto; negativos = fisica real nocturna).
        // M-irtam-replay-A: en replay, muestra al epoch.
        // M-irtam-replay-024 (ruling R2 PERF): consume del worker, jamas
        // muestrea en caliente (render-path wait-free).
        if (impl->replayMode && impl->replayEpoch > 0.0) {
            IrtamBracketView v;
            if (!consumeIrtamBracket(1, v)) return;
            const std::vector<float>& v0 =
                (impl->mapVariable == 10) ? v.a0 : v.b0;
            const std::vector<float>& v1 =
                (impl->mapVariable == 10) ? v.a1 : v.b1;
            GridData g = lerpBracketGrid(v0, v1, v.t0, v.t1,
                                         impl->replayEpoch);
            if (!g.valid) return;
            impl->tecLayer.setDisplaceCentered(false);
            impl->shellLayer.setDisplaceCentered(false);
            impl->tecLayer.clearRange();
            if (impl->mapVariable == 10) {
                for (float& vv : g.values)
                    if (vv < 0.0f) vv = 0.0f;
            }
            updateMainGrid(g);
            return;
        }
        auto b = impl->getIrtam();
        if (!b || !b->valid) return;
        const GridData& src =
            (impl->mapVariable == 10) ? b->b0 : b->b1;
        if (src.values.empty() || !src.valid) return;
        impl->tecLayer.setDisplaceCentered(false);
        impl->shellLayer.setDisplaceCentered(false);
        impl->tecLayer.clearRange();
        if (impl->mapVariable == 10) {
            GridData g = src;  // copia display-only para el clamp
            for (float& v : g.values)
                if (v < 0.0f) v = 0.0f;
            updateMainGrid(g);
        } else {
            updateMainGrid(src);  // B1 lineal, unidad "[]"
        }
    } else {
        return;
    }

    if (impl->colormapOverride) {
        impl->tecLayer.setColormap(CM_NAMES[impl->manualColormap & 3]);
    } else {
        int cm = VAR_AUTO_CM[impl->mapVariable];
        impl->tecLayer.setColormap(CM_NAMES[cm]);
        impl->manualColormap = cm;   // resincronizar el desplegable con el automatico
    }

    // Sincronizar el override de colormap tambien a los puntos GIRO (IonosondeLayer):
    // override manual en el desplegable "Colormap" sobreescribe la metric de los puntos;
    // en auto, los puntos usan el colormap asociado a su metric.
    if (impl->colormapOverride) {
        impl->ionosondeLayer.setPointColormapOverride(CM_NAMES[impl->manualColormap & 3]);
    } else {
        impl->ionosondeLayer.setPointColormapOverride("");
    }
}

