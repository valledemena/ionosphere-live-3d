#pragma once
// IMP-4a: definicion interna de App::Impl compartida por App.cpp y
// AppSettings.cpp (no forma parte de la API publica de App.h).

#include "App.h"
#include "Utils/SettingsStore.h"
#include "Utils/IgrfDipole.h"
#include "Utils/TopsideProfile.h"
#include "Utils/WindFreshness.h"
#include "Utils/HfP533.h"
#include "Utils/FieldFormat.h"
#include "Utils/IrtamBracket.h"
#include "Utils/IdwInterp.h"
#include "Utils/IdwResidual.h"
#include "Utils/GridBlend.h"
#include "Utils/GiroHelpers.h"
#include "Utils/StationMerge.h"

#include <glad/glad.h>
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/matrix_inverse.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <cstdio>
#include <cstdarg>
#include <cmath>
#include <ctime>
#include <vector>
#include <string>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <filesystem>
#include <map>
#include <mutex>
#include <thread>
#include <memory>
#include <chrono>

#include "Render/Shader.h"
#include "Render/Camera.h"
#include "Render/Framebuffer.h"
#include "Globe/Earth.h"
#include "Globe/Stars.h"
#include "Globe/Atmosphere.h"
#include "Globe/Terminator.h"
#include "Ionosphere/GridLayer.h"
#include "Data/Alerts.h"
#include "Utils/Exporter.h"
#include "stb_image_write.h"   // DW.45 captura F9
#include "Utils/Godrays.h"
#include "Utils/Tour.h"
#include "Ionosphere/IonosondeLayer.h"
#include "Ionosphere/SolarWindLayer.h"
#include "Ionosphere/AuroraCurtains.h"   // DW.28 V7
#include "Ionosphere/LowerIonoLayers.h"  // DW.29 V10a
#include "Ionosphere/MidIonoLayers.h"    // DW.30 V10b
#include "Ionosphere/HeliosphereView.h"  // DW.33 V11a
#include "Ionosphere/HeliosphereProbes.h"  // DW.34 V11b
#include "Data/DataManager.h"
#include "Data/EsaAdapter.h"
#include "Data/GloTecAdapter.h"
#include "Data/PeriodicWait.h"   // bucle del backfill periodico (test de plazo)
#include "Data/GloTecBackfill.h"  // C1b: plan del backfill (profundidad/horizonte)
#include "Data/GiroAdapter.h"
#include "Data/TecCache.h"  // M10: cache TEC en disco
#include "Data/SdoImageAdapter.h"  // M11: disco solar
#include "UI/SunPanel.h"  // M11: ventana Sun
#include "Data/Kc2gAdapter.h"   // M4R-A: failover kc2g (FASE A sellada)
#include "Utils/Paths.h"        // cache configurable: raiz de la familia "cache"
#include "Utils/AppCfg.h"       // cacheDir <ruta> (parser extraido, testeable)
#include "Data/SolarIndicesAdapter.h"
#include "Data/SolarWindAdapter.h"
#include "Utils/SolarWindDelay.h"   // DW.20: retardo L1 -> Tierra (x/v)
#include "Data/RadioPropagationAdapter.h"
#include "Data/AuroraAdapter.h"
#include "Data/EbroAdapter.h"
#include "Data/XrayAdapter.h"
#include "Data/DiasAdapter.h"
#include "Data/IrtamCoeffAdapter.h"  // M-IRTAM-F2 (P4): backfill gambit + bundle
#include "Data/IrtamCoeffCache.h"  // M-IRTAM-F2 (P1b): flip aditivo (buckets)
#include "Data/IrtamCoeffParse.h"  // M-IRTAM-F2 (P1b): flip aditivo (parse)
#include "Data/IrtamGridEval.h"    // M-IRTAM-F2 (P1b): eval Jones-Gallet 46x45
#include "Data/IrtamState.h"       // M-IRTAM-F2 (P5): estados honestos + replay
#include "Data/ProviderStatus.h"  // M-prov-matrix (048): matriz de estado (puro)
#include "Ionosphere/FaradayLayer.h"
#include "Ionosphere/RefShells.h"
#include "Ionosphere/GeospaceOverlays.h"   // port web: Dst ring + electrojets + grey line
#include "Ionosphere/MagnetosphereLayer.h" // port web: magnetopausa Shue + dipolo
#include "Ionosphere/SolarWindRiver.h"     // port web: rio de particulas del viento solar
#include "Ionosphere/VanAllenBelts.h"      // port web: cinturones de radiacion
#include "Ionosphere/WestFordRing.h"       // port web: anillo West Ford 1963
#include "Data/WsprAdapter.h"              // port web: spots WSPRnet (red)
#include "Data/CmeAdapter.h"               // port web: ENLIL WSA (red)
#include "Data/StormAdapter.h"             // port web: avisos NWS (red)
#include "Data/FlareAdapter.h"             // Lote 4C: fulguraciones DONKI (red)
#include "Data/SolImageAdapter.h"          // Lote 4B: LASCO C2 / D-RAP (red)
#include "Data/TleAdapter.h"               // Lote 4A: catalogo TLE (red)
#include "Ionosphere/SatellitesLayer.h"    // Lote 4A: satelites sobre el globo
#include "Ionosphere/WsprArcs.h"           // port web: arcos WSPR
#include "Ionosphere/CmeLayer.h"           // port web: frente CME
#include "Ionosphere/WhistlerLayer.h"      // port web: sprites + whistlers
#include "UI/GeospacePanel.h"              // Lote 3: panel de datos externos
#include "UI/SolarImagesPanel.h"           // Lote 4B: ventana Solar imagery
#include "UI/ParkerPanel.h"                // Lote 5D: espiral de Parker (2D)
#include "UI/VoyagerPanel.h"               // Lote 5B: Voyager 1/2 (Horizons)
#include "Data/AeAdapter.h"                // Lote 5A: AE real (Kyoto WDC)
#include "Ionosphere/VolumeRenderer.h"
#include "Ionosphere/SliceLayer.h"
#include "Ionosphere/HFTraceLayer.h"    // M8 (plan 11): capa HF multi-salto
#include "Ionosphere/LayerProfile.h"
#include "Ionosphere/DensityVolume.h"
#include "Ionosphere/VolumeBuildKey.h"   // Ruling 190 (b): guard anti-stall
#include "Utils/SolarPosition.h"
#include "Utils/CoordinateSystem.h"

// DW.52-S10: resultado publicado por el worker del volumen.
struct VolumeBuild {
    DensityVolume vol;
    PeakGrids pk;
    GridData tecModel, flatH;
};

struct App::Impl {
    // E3: ultimo texto de settings escrito (autosave solo si cambia).
    std::string lastSavedSettings;
    // --- Bundles publicados por el hilo worker (inmutables, refcount) ---
    struct TecBundle { GridData grid; bool simulated = false; bool fromCache = false; };  // M10: badge cache
    struct IndicesBundle {
        IndexSnapshot snap;
        std::vector<IndexHistoryPoint> kp, dst, f107, ssn;
        std::vector<sundisk::Sunspot> spots;  // M11: manchas (vienen con sidx.fetch)
    };
    struct WindBundle {
        SolarWindSample latest;
        std::vector<SolarWindSample> fullHist;  // DW.20: retardo L1 x/v
        std::vector<SolarWindHistoryPoint> bzHist;
        // Bx GSE (nT) de la misma ventana, para el panel de la espiral de
        // Parker. Vacio si el feed no publica bx: no se rellena con ceros.
        std::vector<SolarWindHistoryPoint> bxHist;
        bool simulated = true;
        std::string error;
    };
    struct AuroraBundle { GridData grid; std::string error; };
    struct RadioBundle {
        RadioPropSample latest;
        std::vector<RadioPropHistoryPoint> aeHist, s4Hist;
        bool simulated = true;
        bool usedGiro = false;
        std::string error;
    };
    struct XrayBundle { XraySample latest; };
    struct SdoBundle { SdoImage img; };  // M11: frame SDO publicado
    // M-IRTAM-F2 (P4, F2-R2): el bundle VIENE del adapter (estructura final +
    // valid). P4 publica valid=false siempre; P1b hara flip aditivo.
    mutable std::mutex bundleMutex;
    std::shared_ptr<const TecBundle> tec;
    std::shared_ptr<const IndicesBundle> indices;
    std::shared_ptr<const WindBundle> wind;
    std::shared_ptr<const AuroraBundle> auroraB;
    std::shared_ptr<const RadioBundle> radio;
    std::shared_ptr<const XrayBundle> xray;
    std::shared_ptr<const SdoBundle> sdoB;  // M11
    std::shared_ptr<const irtamfetch::IrtamBundle> irtam;  // M-IRTAM-F2 (P4)
    // M-prov-matrix (048): snapshots de estado por proveedor (solo lectura
    // del estado ya computado; se escriben junto a cada publicacion de
    // bundle y se leen en el gather del panel). provCopy = copia para
    // construir filas fuera del lock.
    provstatus::Snapshot provBoard[provstatus::PROV_COUNT];
    provstatus::Snapshot provCopy[provstatus::PROV_COUNT];
    std::shared_ptr<const TecBundle> getTec() const { std::lock_guard<std::mutex> lk(bundleMutex); return tec; }
    std::shared_ptr<const IndicesBundle> getIndices() const { std::lock_guard<std::mutex> lk(bundleMutex); return indices; }
    std::shared_ptr<const WindBundle> getWind() const { std::lock_guard<std::mutex> lk(bundleMutex); return wind; }
    std::shared_ptr<const AuroraBundle> getAurora() const { std::lock_guard<std::mutex> lk(bundleMutex); return auroraB; }
    std::shared_ptr<const RadioBundle> getRadio() const { std::lock_guard<std::mutex> lk(bundleMutex); return radio; }
    std::shared_ptr<const XrayBundle> getXray() const { std::lock_guard<std::mutex> lk(bundleMutex); return xray; }
    std::shared_ptr<const SdoBundle> getSdo() const { std::lock_guard<std::mutex> lk(bundleMutex); return sdoB; }  // M11
    std::shared_ptr<const irtamfetch::IrtamBundle> getIrtam() const { std::lock_guard<std::mutex> lk(bundleMutex); return irtam; }  // M-IRTAM-F2 (P4)
    // Hilo worker de red + progreso de carga inicial.
    std::thread volThread;                 // DW.52-S10
    std::mutex volMutex;
    std::condition_variable volCv;
    bool volStop = false, volPending = false;
    VolumeBuildKey volKey;
    std::vector<StationSample> volSamples;
    glm::vec3 volSun = glm::vec3(1.0f, 0.0f, 0.0f);
    double volEpoch = 0.0, volF107 = 120.0, volFlare = 1.0;
    std::shared_ptr<const VolumeBuild> volPublished;
    const VolumeBuild* volConsumed = nullptr;
    std::thread fetchThread;
    // M0.2: las precargas en background pasan de detach() a miembros joinables
    // (cerrar la ventana durante una precarga podia usar impl tras liberarlo).
    std::thread histPreloadThread;
    // Mutex compartido entre el backfill (precarga inicial y periodo) y el
    // worker: las descargas GloTEC no pueden entrelazarse. La precarga lo
    // Tomado EN LARGO (va a durar minutos); el worker lo intenta con
    // try_lock y salta el pase de TEC si esta ocupado.
    std::mutex tecDownloadMutex;
    // Despertar YA al hilo de precarga/periódico cuando la UI cambia la
    // profundidad (no esperar al siguiente ciclo de 1 h).
    std::thread catalogPreloadThread;
    std::thread irtamBackfillThread;  // M-IRTAM-F2 (P4): backfill gambit (joinable, M0.2)
    std::atomic<bool> shutdownRequested{false};
    std::atomic<int> loadTotal{6}, loadDone{0};
    std::atomic<bool> initialLoadDone{false};

    Camera camera;
    Shader earthShader;
    Shader starShader;
    Shader atmosphereShader;
    Shader bloomShader;
    Shader compositeShader;
    Shader temporalShader;   // DW.22: acumulacion temporal (flag OFF)
    Framebuffer histFBO[2];
    bool temporalAccum = false;
    bool temporalClear = false;
    int temporalCur = 0;
    int temporalResets = 0;
    double temporalLastAgg = 0.0;
    Shader terminatorShader;
    Earth earth;
    Stars stars;
    Atmosphere atmosphere;
    Terminator terminator;
    GridLayer tecLayer;
    GridLayer shellLayer;   // outer shell (isosuperficie anidada, imagen 1)
    IonosondeLayer ionosondeLayer;
    DataManager dataManager;
    GiroAdapter giro;
    DiasAdapter dias;   // complemento europeo (misma StationSample)
    // M4R-A (FASE A): failover-only de GIRO via prop.kc2g.com. lgdc
    // sigue primario escalonado; kc2g entra SOLO si lgdc falla.
    Kc2gAdapter kc2g;
    // Fusion catalogo-GIRO + kc2g del modo fallback (solo hilo de
    // render; se reconstruye al llegar batch nuevo — kc2gMergedStamp).
    std::vector<StationSample> kc2gMerged;
    double kc2gMergedStamp = -1.0;
    // Fuente ionosferica activa (badge UI GIRO-live/kc2g-fallback/model).
    enum IonSource { SRC_MODEL = 0, SRC_GIRO_LIVE = 1, SRC_KC2G_FALLBACK = 2 };
    std::atomic<int> ionSourceMode{SRC_MODEL};
    std::atomic<bool> catalogDone{false};   // catalogo GIRO intentado (exito o no)
    SolarWindLayer solarWindLayer;
    FaradayLayer faradayLayer;
    RefShells refShells;
    bool refShellsVisible = false;
    // Port de la demo web: capas geospace con datos ya presentes en el motor.
    GeospaceOverlays geospace;
    bool dstRingVisible = false;      // anillo Dst (indice de tormenta)
    bool electrojetVisible = false;   // bucles aurorales coloreados por AE
    bool greylineVisible = false;     // cinta del terminador (+/-7.5 grados)
    // Lote 2 del port web: cavidad magnetosferica, cinturones y anillo 1963.
    MagnetosphereLayer magnetosphere;  // magnetopausa Shue-1998 + lineas dipolares
    SolarWindRiver swRiver;            // rio de particulas del viento solar (web)
    VanAllenBelts vanAllen;            // tori L=1.5 y L=4.2-0.08*Kp
    WestFordRing westFord;             // banda de dipolos de 1963 (estatica)
    bool magnetosphereVisible = false;
    bool thickFieldLines = false;   // DW.21: flag OFF por defecto
    bool magnetosphereFieldLineV2 = false; // DW.87 PR2: flag OFF por defecto
    bool magnetosphereMouthFunnel = false; // DW.74-DE P1: flag OFF por defecto
    bool swRiverVisible = false;
    bool instancedParticles = false;   // DW.23 V3a: flag OFF por defecto
    bool windStateMode = false;        // DW.31 V12: flag OFF por defecto
    bool tfSimulation = false;         // DW.24 V3b: flag OFF por defecto
    bool vanAllenVisible = false;
    bool westFordVisible = false;
    // Lote 3 del port web: capas con datos externos propios (red). Solo
    // descargan mientras su capa esta visible.
    WsprAdapter wsprAdapter;
    CmeAdapter cmeAdapter;
    StormAdapter stormAdapter;
    // Lote 4: imagenes solares y fulguraciones (fetch propio, off por defecto).
    FlareAdapter flareAdapter;
    FlareSnapshot flareSnap;
    double flareSnapTime = -1.0;
    double flareNextFetch = 0.0;
    // Lote 5C: catalogo RBE de DONKI (eventos del cinturon externo).
    RbeAdapter rbeAdapter;
    RbeSnapshot rbeSnap;
    double rbeSnapTime = -1.0;
    double rbeNextFetch = 0.0;
    // Lote 5A: AE real de Kyoto WDC (sustituye el proxy por Kp cuando llega).
    AeAdapter aeAdapter;
    AeSnapshot aeSnap;
    double aeSnapTime = -1.0;
    double aeNextFetch = 0.0;
    SolImageAdapter solImages;
    std::atomic<bool> solKick{false};   // Refresh del panel Solar imagery
    double solNextFetch = 0.0;
    // Lote 4A: satelites (TLE). Solo descarga con la capa visible.
    TleAdapter satAdapter;
    SatellitesLayer satLayer;
    TleSnapshot satSnap;
    double satSnapTime = -1.0;
    double satNextFetch = 0.0;
    bool satSchedulePending = false;  // hay que recalcular tras el fetch en curso
    unsigned long satGeneration = 0;
    bool satVisible = false;
    // C2b: grupos de CelesTrak seleccionados, tal cual van a settings.cfg
    // ("active" o "active,stations"). El adaptador los valida igualmente.
    std::string satGroups = "amateur,stations";
    WsprArcs wsprArcs;
    CmeLayer cme;
    WhistlerLayer whistlers;
    WsprSnapshot wsprSnap;
    CmeSnapshot cmeSnap;
    StormSnapshot stormSnap;
    double wsprSnapTime = -1.0, cmeSnapTime = -1.0, stormSnapTime = -1.0;
    double wsprNextFetch = 0.0, cmeNextFetch = 0.0, stormNextFetch = 0.0;
    bool wsprVisible = false;         // arcos WSPR (10 min TTL)
    bool cmeVisible = false;          // frente CME segun ETA ENLIL
    bool whistlerVisible = false;     // sprites + whistlers (avisos NWS)
    // Bordes de visibilidad: encender una casilla (menu o panel) fuerza el
    // primer fetch sin esperar al intervalo.
    bool wsprWasVisible = false, cmeWasVisible = false, whistlerWasVisible = false;
    bool geoPanelWasOpen = false;
    // El bloque "Provider status" abierto tambien mantiene vivas las tres
    // fuentes con fetch propio (matriz = vista de estado, no solo diagnostico).
    bool provStatusOpen = false, provStatusWasOpen = false;
    GridLayer auroraLayer;
    AuroraCurtains auroraCurtains;     // DW.28 V7: flag OFF por defecto
    bool auroraCurtainsEnabled = false;
    LowerIonoLayers lowerLayers;       // DW.29 V10a: flags OFF por defecto
    bool dLayerEnabled = false;
    bool es3dEnabled = false;
    MidIonoLayers midLayers;           // DW.30 V10b: flags OFF por defecto
    bool plasmaEnabled = false;
    bool anomalyEnabled = false;
    bool toiEnabled = false;
    HeliosphereView helio;             // DW.33 V11a: flag OFF por defecto
    bool heliosphereView = false;
    float helioOpacity = 1.0f;   // multiplicador visual de la espiral (0..4)
    HeliosphereProbes helioProbes;     // DW.34 V11b: flags OFF por defecto
    bool probeMarkersEnabled = false;
    bool moonCrossingEnabled = false;
    EbroAdapter ebro;
    Framebuffer sceneFBO;
    Framebuffer limbFBO;            // UI-117B: lupa en modo Chapman (blit post-3b)
    bool limbCatReady = false;      // idem: blit ejecutado este frame
    Framebuffer bloomFBO[2];
    Framebuffer compFBO;            // M'-2: destino del composite con god rays ON
    Shader godraysShader;           // M'-2: pase god rays post-composite

    Shader tecShader;

    GLuint quadVAO = 0;
    GLuint quadVBO = 0;

    float time = 0.0f;
    bool bloomEnabled = true;
    float bloomThreshold = 0.72f;  // bright-pass threshold (scene luminance)
    float bloomIntensity = 1.0f;   // blur pass gain
    float bloomStrength = 0.55f;   // composite add amount
    bool toneMap = true;           // ACES en composite (bypass exacto si off)
    float exposure = 1.12f;        // M1: calibrado para ACES+sRGB (era 1.0 a mano)
    bool cinematicGrade = false;   // DW.25 V5a: flag OFF por defecto
    bool captureRequested = false; // DW.45: F9
    bool captureHeld = false;
    float gradeGrain = 0.03f;      // amplitud del grano (LDR)
    float gradeVignette = 0.35f;   // intensidad de la vineta (LDR)
    float gradeCA = 0.003f;        // offset radial por canal (LDR)
    bool lut3dEnabled = false;     // DW.27 V5b: flag OFF por defecto
    bool dofEnabled = false;       // DW.43 V6: flag OFF por defecto
    float dofStrength = 4.0f;      // pixeles de desenfoque radial
    float lutContrast = 1.0f;
    float lutSaturation = 1.0f;
    float lutLift = 0.0f;
    GLuint lut3dTexture = 0;
    bool bloomMipEnabled = false;  // DW.27 V5b: flag OFF por defecto
    Shader bloomDownShader;
    Shader bloomUpShader;
    Framebuffer bloomMipFBO[3];
    int msaaSamples = 0;           // M1: MSAA de escena 0/2/4 (default 0, persistible)
    bool cineMode = false;         // cinema: auto-rotation (key C)
    float cineSpeed = 0.05f;       // rad/s de auto-rotacion en modo cine
    bool godraysEnabled = true;    // M'-2: god rays screen-space (S-2 sombra intacta)
    bool hideUI = false;           // ocultar toda la UI (key H)
    bool cPrev = false, hPrev = false, ePrev = false, tPrev = false;
    bool exportReq = false;   // S-1: tecla E -> volcar PNG+CSV tras el composite
    bool tourOn = false;      // S-4: tour didactico (tecla T)
    bool tourPaused = false;  // tour v2: pausa (Espacio)
    int tourStop = -1;        // tour v2: parada aplicada (-1 = ninguna)
    bool tourCaptured = false;  // tour v2: captura de la parada ya pedida
    bool tourSpacePrev = false, tourLeftPrev = false, tourRightPrev = false;
    std::string captureName;  // tour v2: nombre explicito de la proxima captura
    bool tourSpanish = true;  // idioma del overlay del tour
    float tourT = 0.0f;       // reloj del tour (solo avanza con dato listo)
    alerts::Engine alerts_;   // S-5: motor de reglas sobre bundles (hilo ppal)
    float cineHintUntil = 0.0f;
    char hintMsg[64] = "";
    // Espejos persistentes de UI (antes static locales / locales de panel).
    float altKm = 300.0f;
    int giroMode = 0;
    float giroPointSize = 11.0f;
    float aurOpacity = 0.85f;
    bool tecVisible = true;
    bool giroStationsVisible = true;
    bool auroraVisible = true;
    bool showEarth = true, showAtmosphere = true, showStars = true;
    // UI-087: flags de flotantes del menu Windows (sin persistencia; default true = conducta actual).
    bool showWinCircuit = true, showWinLegend = true, showWinAlt = true;
    bool showWinLimb = true, showWinTime = true;
    // UI-117C: watchdog de stalls (solo traza stderr, sin comportamiento).
    double watchVolMs = 0.0;   // ms del rebuild del volumen en este frame
    int watchBundles = 0;      // bundles aplicados en este frame

    // M-7: muestras de frame-time por etapa (solo si frameStatsEnabled).
    // OFF por defecto; p50/p95 a stderr cada 10 s. Sin cambio visual.
    bool frameStatsEnabled = false;
    double frameStatsLastPrint = 0.0;
    struct FrameSamples {
        static constexpr std::size_t kMax = 600;
        std::vector<float> poll, update, render, swap, total;
        void add(float po, float up, float re, float sw, float to) {
            if (poll.size() >= kMax) return;
            poll.push_back(po); update.push_back(up); render.push_back(re);
            swap.push_back(sw); total.push_back(to);
        }
        void clear() { poll.clear(); update.clear(); render.clear(); swap.clear(); total.clear(); }
    } frameSamples;
    int watchFocused = -1;     // ultimo foco visto (-1 = sin inicializar)
    bool terminatorVisible = true;
    float nightLevel = 0.45f;   // night-side brightness (earth.frag u_night)
    float cloudAmt = 0.55f;     // 0 = clear, 1 = overcast (earth.frag u_cloudAmt)
    // M6 (plan 9.4): 0 = High (raymarch 14x5), 1 = LUT (12 muestras + tabla
    // de transmittance horneada en Atmosphere::init); default High (v2, R2).
    int atmoQuality = 0;
    bool physicalSkyEnabled = false;   // DW.42 V4: flag OFF por defecto
    float atmoIntensity = 1.0f;   // slider 0.25-2 (atmosphere.frag u_intensity)
    float tecOpacity = 1.0f;
    // Variable del mapa de colores esferico (Seccion A del plan + Fase 5):
    // 0=TEC(GloTEC), 1=foF2, 2=MUF, 3=hmF2, 4=NmF2 (1-4 GIRO),
    // 5-7 derivados Radio, 8-9 IRTAM retrospectivo (M-IRTAM-F2 P4).
    // 5=LUF, 6=FOT, 7=Spread-F (5-7 derivados GIRO via RadioPropagationAdapter).
    int mapVariable = 0;
    // Colormap manual (override): si colormapOverride es true, el colormap elegido
    // en el desplegable "Colormap" (manualColormap 0..3) gana sobre el automatico
    // de la variable. Si es false, cada variable fija su colormap por defecto.
    bool colormapOverride = false;
    int manualColormap = 0;   // 0=viridis,1=inferno,2=plasma,3=turbo

    // Relieve 3D estilo volumetric (imagen 1): la cáscara se deforma con el valor.
    bool reliefOn = true;
    float reliefAmp = 0.025f;  // amplitud base (radio planetario = 1.0)
    bool stormSwell = true;    // amp efectiva x (1 + Kp/6): respira con el evento
    bool outerShell = true;    // segunda isosuperficie anidada
    float shellOpacity = 0.45f;
    int shellColormap = 1;     // 0=viridis,1=inferno,2=plasma,3=turbo (como Variable)

    // Viento solar (Fase 4): estado de la capa de flechas 3D.
    bool swArrowsVisible = false;
    int swArrowMode = 0;       // 0=color por velocidad, 1=color por Bz
    float swArrowScale = 1.0f;

    // Propagacion HF + Faraday (Fase 5).
    bool faradayVisible = false;
    int faradayMode = 0;       // 0=longitud por valor, 1=longitud fija + color
    float faradayScale = 1.0f;

    // M8 (plan 11): capa HF multi-salto + panel «Circuit».
    HFTraceLayer hfTrace;
    bool hfTraceVisible = false;   // toggle capa, off por defecto (plan 11.4, persist)
    float hfFreqMHz = 14.0f;       // slider 1-30 MHz (persist; TX/RX no - sello P6)
    std::string hfTxCode;          // "" = sigue al pin; si tampoco, DB049 (default demo)
    std::string hfRxCode;          // "" = EG931 (default demo)
    bool hfPickRx = false;         // «Pick RX...» activo (consume el click, no toca el pin)
    bool hfCircuitDirty = true;    // freq/TX/RX cambiados -> rebuild al proximo update
    bool hfPanelOpen = false;      // panel «Circuit» desplegado (alimenta el update)
    // DW.15: frescura del dato GIRO en el epoch del circuito; si no hay
    // dato real, el panel dice "sin datos" y no se dibuja ribbon/marcadores.
    bool hfCircuitFresh = true;
    double hfCircuitGapSec = 0.0;
    double hfCircuitHistSpan = 0.0;   // amplitud del rango de la fuente activa
    std::string hfCircuitSource = "GIRO";  // "GIRO" o "kc2g"
    long long hfGridStamp = 0;     // identidad de los grids cacheados del circuito
    GridData hfFoF2Grid, hfHmF2Grid, hfLufGrid;   // caches (giroInterpGrid x2 + LUF M7)
    hfp533::EsSummary hfEs{};   // DW.61-S9: foEs/fbEs del catalogo

    // Estacion GIRO bajo el cursor (hover) y fijada con click (pin, por codigo
    // URSI para que sobreviva al refresco incremental de muestras).
    int hoveredStation = -1;
    std::string pinnedCode;
    // Hover-solo en leyenda: que entrada aislar (None = todo normal).
    // Se calcula en ImGui y se aplica en el render 3D del frame siguiente.
    enum class SoloTarget { None, Main, Peak, Model, Volume };
    SoloTarget legendSolo = SoloTarget::None;
    bool mouseLeftPrev = false;
    double mouseDownX = 0.0, mouseDownY = 0.0;

    // Replay temporal de TEC: anillo de grids reales de la sesion (cada fetch
    // de 5 min). Live = ultimo grid; Replay = interpolacion entre frames.
    std::vector<GridData> tecHist;
    bool replayMode = false;
    double replayPos = 0.0;      // posicion en frames (fraccionaria)
    bool replayPlaying = false;
    float replaySpeed = 2.0f;    // frames por segundo
    int preReplayVar = 0;
    // M-irtam-replay-A (ruling R1) + Opcion B: cursor primario = epoch
    // continuo sobre la ventana de union (168 h IRTAM + 72 h TEC).
    // replayPos se deriva del epoch para el lerp TEC interno (inversion
    // mecanica).
    double replayEpoch = -1.0;   // epoch continuo UTC (s)
    // M-irtam-replay-031 (ruling toggle) + Opcion B: bucle por capa
    // (false = union 168 h, defecto R2-023). NO se persiste en settings
    // (lección partición).
    bool replayLayerLoop = false;
    // DW.14: contadores del loop por capa (se reinician al cerrar cada loop).
    int replayLoopClusters = 0;
    int replayLoopJumps = 0;
    double replayLoopSkippedSec = 0.0;
    long long replayLoopIntervalsNoData = 0;
    // Muestra IRTAM = BRACKET entregado por el worker (M-irtam-replay-028):
    // endpoints para lerp en render por cursor; pairKind 0 = F/H, 1 = B0B1.
    struct IrtamReplaySample {
        long long epochSlot = -1;
        int pairKind = -1;
        GridData gA0, gA1, gB0, gB1;
        double t0 = 0.0, t1 = 0.0;
        bool have = false;
        bool clamped = false;
    };
    IrtamReplaySample irtamSample_;
    // M-irtam-replay-024 (ruling R2 PERF): worker asincrono dueño del
    // muestreo; el render solo consume la ultima muestra lista (handoff
    // corto). Peticion idempotente {par, slot, epoch}; en miss se sigue
    // pintando la muestra anterior (stale autodeclarado por el badge).
    std::thread irtamSampleThread;  // joinable, M0.2 (join en shutdown)
    std::mutex irtamSampleMutex;    // handoff corto muestra+peticion
    struct IrtamSampleRequest {
        int pairKind = -1;
        long long epochSlot = -1;
        double epoch = 0.0;
        bool pending = false;
    };
    IrtamSampleRequest irtamSampleReq_;
    std::atomic<bool> irtamSampleBusy{false};
    // M-irtam-replay-028: memos App-level SOLO-worker (el render no los toca;
    // sin locks). IrtamCoeffCache INTOCABLE: el memo invalida por mtime y ante
    // cualquier duda corre loadCached completo (heal/prune preservados).
    struct IrtamScanMemo {
        std::filesystem::file_time_type dirMtime{};
        bool valid = false;
        struct Entry {
            std::string param;
            double tovEpoch = 0.0;
            std::string path;
        };
        std::vector<Entry> entries;
    };
    IrtamScanMemo irtamScanMemo_;
    // Rejillas por TOV (param,tov) para endpoints compartidos entre brackets
    // consecutivos (FIFO cap 16 ~ 132 KB). Solo-worker.
    // P0-4 fix: store() devuelve el shared_ptr colocado; gridFor copia fuera
    // del memo ANTES de re-llamar a store() (una eviccion invalidaria un
    // puntero crudo aun no consumido). Sin crudo: 0 punteros colgantes.
    struct IrtamTovGridMemo {
        std::map<std::pair<std::string, double>,
                 std::shared_ptr<const std::vector<float>>> grids;
        std::vector<std::pair<std::string, double>> order;
        static constexpr std::size_t kCap = 16;
        std::shared_ptr<const std::vector<float>> find(const std::string& p,
                                                       double tov) const {
            auto it = grids.find({p, tov});
            return it == grids.end() ? nullptr : it->second;
        }
        std::shared_ptr<const std::vector<float>> store(
            const std::string& p, double tov, std::vector<float>&& v) {
            const auto k = std::make_pair(p, tov);
            if (auto hit = find(p, tov)) return hit;
            if (order.size() >= kCap) {
                grids.erase(order.front());
                order.erase(order.begin());
            }
            auto ptr = std::make_shared<const std::vector<float>>(std::move(v));
            grids[k] = ptr;
            order.push_back(k);
            return ptr;
        }
    };
    IrtamTovGridMemo irtamTovMemo_;
    // Cache de muestras GIRO interpoladas al tiempo de replay (se reconstruye
    // cuando replayPos avanza; en live se usan las muestras directas).
    std::vector<StationSample> giroReplayCache;
    // Ultimos bundles consumidos (hilo principal; evita re-aplicar).
    std::shared_ptr<const TecBundle> lastTec;
    std::shared_ptr<const IndicesBundle> lastIndices;
    std::shared_ptr<const WindBundle> lastWind;
    wind::State windStateInfo;       // DW.60-S8: Fresh/Stale/NoData
    int windLoggedStaleMin = -1;     // throttling del log [Wind] stale
    std::shared_ptr<const AuroraBundle> lastAurora;
    std::shared_ptr<const RadioBundle> lastRadio;
    std::shared_ptr<const XrayBundle> lastXray;
    std::shared_ptr<const SdoBundle> lastSdo;  // M11
    // M11: Sun (disco SDO + ARs).
    // P0-5(a): compartidos con fetchWorker (App.cpp runSdo lee 341-343) y UI
    // main (checkbox/menu/SunPanel). Atomicos: torn values imposibles.
    std::atomic<int> sunProduct{0};             // 0=HMIIF 1=A304 (click alterna)
    std::atomic<bool> sunVisible{true};         // toggle Globe + gate de trafico
    GLuint sunTex[2] = {0, 0};      // D1: una por producto (toggle = 1 frame)
    int sunTexW[2] = {0, 0}, sunTexH[2] = {0, 0};
    double sunUpTime[2] = {-1.0, -1.0};  // ultimo subido por producto (hilo main)
    std::atomic<bool> sdoKick{false};  // M11: click en Sun despierta al worker ya
    double sunImgTime[2] = {-1.0, -1.0};  // epoch mostrada por producto
    SunPanel sunPanel;              // M11: ventana (UI/SunPanel.h)
    SunGeom sunGeom;                // persistente (settings sunWin*)
    // Lote 3: panel Geospace (datos WSPR / ENLIL / NWS resumidos).
    GeospacePanel geoPanel;
    GeospaceGeom geoGeom;           // persistente (settings geoWin*)
    bool geoPanelOpen = false;      // ventana cerrada por defecto
    // Lote 4B: ventana "Solar imagery" (LASCO C2 + D-RAP).
    SolarImagesPanel solarPanel;
    SolImagesGeom solGeom;          // persistente (settings solWin*)
    bool solarPanelOpen = false;    // ventana cerrada por defecto
    // La cache de imagenes se restaura al arrancar, pero la matriz de
    // proveedores no la anuncia como "usada" hasta que la ventana se abre.
    bool solUsed = false;
    // Lote 5D: espiral de Parker (panel 2D cenital). Sin red propia: lee el
    // viento solar y el Bx reales que ya descarga el worker.
    ParkerPanel parkerPanel;
    ParkerGeom parkGeom;            // persistente (settings parkWin*)
    bool parkerPanelOpen = false;   // ventana cerrada por defecto
    // Lote 5B: Voyager 1/2 (JPL Horizons). Fetch propio, solo con la ventana
    // abierta o la matriz de proveedores desplegada; cache de 6 h.
    VoyagerAdapter voyagerAdapter;
    VoyagerPanel voyagerPanel;
    VoyagerGeom voyagerGeom;          // persistente (settings voyWin*)
    VoyagerSnapshot voyagerSnap;
    double voyagerSnapTime = -1.0;
    double voyagerNextFetch = 0.0;
    bool voyagerPanelOpen = false;    // ventana cerrada por defecto
    std::atomic<bool> voyagerKick{false};   // Refresh del panel
    // Volumen + shells de referencia.
    VolumeRenderer volumeLayer;
    bool volumeVisible = false;
    float volumeOpacity = 1.0f;
    int volumeMode = 0;          // 0 = densidad, 1 = capas fijas
    bool pipVisible = false;     // lupa del limbo (magnifier, sin re-render)
    bool labelsVisible = false;  // etiquetas 3D con lider
    float explodeFactor = 1.0f;  // vista explotada x1..x5
    DensityVolume lastVolume;   // ultimo volumen construido (para el slice)
    bool isoBands = false;      // realce de isosuperficies logNe en el volumen
    // Cascaras derivadas del volumen (Fase 2/3, plan volume-derived-shells).
    GridLayer peakShell;        // F2: geometria hm real + color logNe
    bool peakShellVisible = false;
    GridLayer tecColShell;      // TEC modelado (integral) a 300 km planos
    bool tecColVisible = false;
    // Slice QTH-DX: A = pineada, B = hover.
    SliceLayer sliceLayer;
    bool sliceOn = false;
    int sliceSrc = 0;   // 0 = pin+hover, 1 = manual A/B, 2 = punto fijo ±2°
    float sliceLatA = 40.0f, sliceLonA = -4.0f;    // manual A / centro punto
    float sliceLatB = 40.0f, sliceLonB = -100.0f;  // manual B
    std::string sliceA, sliceB;
    float slicePeakLog = 0.0f;  // log10(Ne) maximo del trayecto
    // Anillo protegido (el hilo de precarga escribe mientras el render lee).
    std::mutex tecHistMutex;
    std::atomic<int> histTotal{0}, histDone{0};
    // Bytes de RED reales descargados por los backfills (precarga + periodo):
    // el indicador MB del Timeline ya no estima por frame (histDone x 20 760
    // B contaba igual un frame de cache que uno descargado de la red).
    std::atomic<long long> histNetBytes{0};
    std::atomic<bool> histLoading{false};
    // El worker la activa al publicar el primer TEC real (no mock).
    std::atomic<bool> liveTecArrived{false};
    // M10 (cache TEC en disco): settings + estado de restore.
    // P0-5(c): leido por pushHistoryFrame (histPreloadThread via
    // AppLifecycle.cpp:704/773 y main via consumeBundles) y escrito en
    // loadSettings (main). Atomico: torn values imposibles.
    std::atomic<bool> tecCacheEnabled{true};
    double tecCacheMaxAgeH = 72.0;   // >maxAge puebla replay, no current
    // C1b: 36/144/432 = 6/24/72 h de backfill. atomic: la UI lo escribe y el
    // hilo de precarga lo lee cuando arranca cada pasada (precarga inicial y
    // periodico; el cambio actua en la proxima pasada, y la UI despierta el
    // DW.17: profundidad FIJA al maximo; sin selector ni notify.
    std::atomic<int> tecDepthSlots{glotbf::kDepth72h};
    std::atomic<bool> cacheLoaded{false};     // init-read con frames reales
    std::atomic<double> cacheNewestEpoch{-1.0};
    std::atomic<int> cacheRestored{0};
    // Catalogo GIRO en background.
    std::atomic<bool> catalogReady{false};
    bool catalogApplied = false;

    glm::vec3 sunDirection = glm::vec3(1.0f, 0.3f, 0.5f);

    void updateSunDirection(double utc) {
        // OJO: aqui va tiempo Unix REAL (el bug historico pasaba glfwGetTime(),
        // segundos desde el arranque, y el terminador quedaba congelado en 1970);
        // M2: el epoch lo decide el CALLER (wall-clock en LIVE, replayEpoch en
        // replay) - el sol sigue al dato.
        sunDirection = SolarPosition::getDirection(utc);
    }
};

// IMP-4a: helpers compartidos entre App.cpp y AppSettings.cpp (definidos en
// App.cpp; aqui solo la declaracion).
void buildLut3dTexture(GLuint tex, float contrast, float saturation, float lift);
inline std::vector<std::string> splitGroups(const std::string& csv) {
    std::vector<std::string> out;
    std::string cur;
    for (char c : csv) {
        if (c == ',') {
            if (!cur.empty()) out.push_back(cur);
            cur.clear();
        } else if (c != ' ' && c != '\t' && c != '\r' && c != '\n') {
            cur.push_back(c);
        }
    }
    if (!cur.empty()) out.push_back(cur);
    return out;
}
inline std::string joinGroups(const std::vector<std::string>& keys) {
    std::string out;
    for (const std::string& k : keys) {
        if (!out.empty()) out += ',';
        out += k;
    }
    return out;
}

// IMP-4b: callback de resize definido en App.cpp (comparte los atomicos
// g_pendingResize*) y usado por AppLifecycle.cpp.
void framebufferSizeCallback(GLFWwindow* w, int width, int height);

// IMP-4c: grid operativo S4 definido en AppLoop.cpp y usado por App.cpp.
GridData s4OperativeGrid(const std::vector<StationSample>& samples, int var,
                         int w, int h, double epoch, float f107);

// IMP-4c: simbolos de App.cpp usados por AppLoop.cpp.
extern std::atomic<int> g_pendingResizeW;
extern std::atomic<int> g_pendingResizeH;
glm::vec3 v10bDipoleAxis();
void doExportFrame(int mapVariable, const GridData& grid, int w, int h);

// M-14: helpers compartidos App.cpp / AppRender.cpp.
inline void HelpMarker(const char* text) {
    ImGui::SameLine();
    ImGui::TextDisabled("(?)");
    if (ImGui::IsItemHovered()) {
        ImGui::BeginTooltip();
        ImGui::PushTextWrapPos(ImGui::GetFontSize() * 35.0f);
        ImGui::TextUnformatted(text);
        ImGui::PopTextWrapPos();
        ImGui::EndTooltip();
    }
}

struct SatGroupPreset {
    const char* label;
    const char* keys;
};
inline constexpr SatGroupPreset kSatGroupPresets[] = {
    {"Amateur + stations", "amateur,stations"},
    {"Amateur", "amateur"},
    {"Stations", "stations"},
    {"Weather", "weather"},
    {"GPS", "gps-ops"},
    {"Science", "science"},
    {"Active (large download)", "active"},
};
inline constexpr int kSatGroupPresetCount =
    (int)(sizeof(kSatGroupPresets) / sizeof(kSatGroupPresets[0]));
