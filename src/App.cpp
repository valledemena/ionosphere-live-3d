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
    struct IrtamTovGridMemo {
        std::map<std::pair<std::string, double>, std::vector<float>> grids;
        std::vector<std::pair<std::string, double>> order;
        static constexpr std::size_t kCap = 16;
        const std::vector<float>* find(const std::string& p, double tov) const {
            auto it = grids.find({p, tov});
            return it == grids.end() ? nullptr : &it->second;
        }
        void store(const std::string& p, double tov, std::vector<float>&& v) {
            const auto k = std::make_pair(p, tov);
            if (grids.find(k) != grids.end()) return;
            if (order.size() >= kCap) {
                grids.erase(order.front());
                order.erase(order.begin());
            }
            grids[k] = std::move(v);
            order.push_back(k);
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
    int sunProduct = 0;             // 0=HMIIF 1=A304 (click alterna)
    bool sunVisible = true;         // toggle Globe + gate de trafico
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
    bool tecCacheEnabled = true;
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

// Marcador "(?)" con tooltip de ayuda. Usar tras el item al que documenta.
// DW.30 V10b: eje dipolar IGRF-14 (marco Tierra), mismo origen que DW.21.
static glm::vec3 v10bDipoleAxis() {
    // DW.54-S2: eje IGRF-14 grado 1 en marco Tierra, fuente unica.
    return igrfdip::dipoleAxisEngine2025();
}

// DW.27 V5b: LUT 3D procedural 32^3. Identidad exacta con
// contrast=1, saturation=1, lift=0; sin asset externo (leccion DW.16).
static void buildLut3dTexture(GLuint tex, float contrast, float saturation, float lift) {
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

static void HelpMarker(const char* text) {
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
    auto gridFor = [&](const std::string& p,
                       double tov) -> const std::vector<float>* {
        if (const auto* hit = tmemo.find(p, tov)) return hit;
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
        tmemo.store(p, tov, std::move(v));
        return tmemo.find(p, tov);
    };
    const std::vector<float>* a0 = gridFor(pA, pb.t0);
    const std::vector<float>* a1 = gridFor(pA, pb.t1);
    const std::vector<float>* b0 = gridFor(pB, pb.t0);
    const std::vector<float>* b1 = gridFor(pB, pb.t1);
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
// (el render interpola por cursor cada frame — simetria TEC).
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

// M0.1: resize diferido. El callback solo encola el tamaño pedido (puede
// dispararse dentro de glfwPollEvents en mitad de un frame); el bucle de
// frames recrea los FBOs con el contexto actual. Los callbacks corren en el
// hilo principal, pero los atómicos dejan la intención explícita.
static std::atomic<int> g_pendingResizeW{0};
static std::atomic<int> g_pendingResizeH{0};

static void framebufferSizeCallback(GLFWwindow* w, int width, int height) {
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

bool App::init(int width, int height, const char* title) {
    // PRIMERA instrucction del arranque (cache configurable, Paths.h): los
    // adaptadores restauran ficheros de cache en sus init() y mas abajo se
    // crean todos los hilos (histPreload/catalogPreload/irtamBackfill y
    // fetchThread) — ninguno debe correr con otra raiz que la configurada.
    applyCacheDirectory();

    winW = width;
    winH = height;

    if (!glfwInit()) {
        fprintf(stderr, "GLFW init failed\n");
        return false;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    // (M0/R6) GLFW_SAMPLES eliminado: el backbuffer por defecto no importa
    // (composite = quad fullscreen; ImGui hace su propio AA). El MSAA real
    // vive desde M1 en el sceneFBO (textura multisample + resolve por blit);
    // el glEnable(GL_MULTISAMPLE) de abajo es su interruptor global.

    window = glfwCreateWindow(winW, winH, title, nullptr, nullptr);
    if (!window) {
        fprintf(stderr, "Window creation failed\n");
        glfwTerminate();
        return false;
    }

    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        fprintf(stderr, "GLAD init failed\n");
        return false;
    }

    printf("[OK] OpenGL %s\n", glGetString(GL_VERSION));
    printf("[OK] Renderer: %s\n", glGetString(GL_RENDERER));

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_MULTISAMPLE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // ImGui
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    ImGui::StyleColorsDark();
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 400");

    // Camera
    impl->camera.position = glm::vec3(0.0f, 0.0f, 3.0f);
    impl->camera.target = glm::vec3(0.0f);
    impl->camera.up = glm::vec3(0.0f, 1.0f, 0.0f);
    impl->camera.fov = 45.0f;
    impl->camera.aspect = (float)winW / winH;
    impl->camera.nearP = 0.1f;
    impl->camera.farP = 100.0f;
    impl->camera.distance = 3.0f;
    impl->camera.rotateX = 0.0f;
    impl->camera.rotateY = 0.0f;

    // Shaders
    if (!impl->earthShader.load("shaders/earth.vert", "shaders/earth.frag")) {
        fprintf(stderr, "Earth shader failed, using fallback\n");
        impl->earthShader.loadFromSource(
            "#version 400 core\n"
            "layout(location=0) in vec3 aPos;\n"
            "layout(location=1) in vec3 aNormal;\n"
            "layout(location=2) in vec2 aTexCoord;\n"
            "uniform mat4 u_model, u_view, u_projection;\n"
            "out vec3 vNormal; out vec2 vTexCoord; out vec3 vFragPos;\n"
            "void main(){\n"
            "  vNormal = mat3(u_model) * aNormal;\n"
            "  vTexCoord = aTexCoord;\n"
            "  vFragPos = vec3(u_model * vec4(aPos, 1.0));\n"
            "  gl_Position = u_projection * u_view * u_model * vec4(aPos, 1.0);\n"
            "}\n",
            "#version 400 core\n"
            "in vec3 vNormal; in vec2 vTexCoord; in vec3 vFragPos;\n"
            "uniform sampler2D u_texture;\n"
            "uniform vec3 u_sunDir;\n"
            "out vec4 fragColor;\n"
            "void main(){\n"
            "  vec3 n = normalize(vNormal);\n"
            "  float diff = max(dot(n, normalize(u_sunDir)), 0.15);\n"
            "  vec3 col = texture(u_texture, vTexCoord).rgb * diff;\n"
            "  fragColor = vec4(col, 1.0);\n"
            "}\n"
        );
    }

    if (!impl->starShader.load("shaders/star.vert", "shaders/star.frag")) {
        impl->starShader.loadFromSource(
            "#version 400 core\n"
            "layout(location=0) in vec3 aPos;\n"
            "layout(location=1) in float aMag;\n"
            "uniform mat4 u_view, u_projection;\n"
            "uniform float u_time;\n"
            "out float vAlpha;\n"
            "void main(){\n"
            "  gl_Position = u_projection * u_view * vec4(aPos * 20.0, 1.0);\n"
            "  vAlpha = 0.3 + 0.7 * (1.0 - aMag / 6.0);\n"
            "  vAlpha *= 0.8 + 0.2 * sin(u_time * 0.5 + aPos.x * 10.0);\n"
            "  gl_PointSize = max(1.0, (3.0 - aMag) * 1.5);\n"
            "}\n",
            "#version 400 core\n"
            "in float vAlpha;\n"
            "out vec4 fragColor;\n"
            "void main(){\n"
            "  vec2 c = gl_PointCoord * 2.0 - 1.0;\n"
            "  float d = dot(c, c);\n"
            "  float a = smoothstep(1.0, 0.0, d) * vAlpha;\n"
            "  fragColor = vec4(1.0, 1.0, 0.95, a);\n"
            "}\n"
        );
    }

    if (!impl->atmosphereShader.load("shaders/atmosphere.vert", "shaders/atmosphere.frag")) {
        // M6 (P7, patron M1): ESPEJO de shaders/atmosphere.{vert,frag}.
        // m6_edits.py genera estas cadenas DESDE los ficheros despues de
        // escribirlos — sync por construccion, no copia a mano.
        impl->atmosphereShader.loadFromSource(
            "#version 400 core\n"
            "layout(location=0) in vec2 aPos;\n"
            "out vec2 vUV;\n"
            "void main(){ vUV = aPos*0.5+0.5; gl_Position = vec4(aPos,0.0,1.0); }\n",
            R"(
#version 400 core
// M6 (plan 9.1): single scattering Rayleigh/Mie con sombra dura del
// planeta. REEMPLAZO TOTAL de la cascara Fresnel pow(3) (dos colores
// constantes por sunAlign, sin profundidad optica) — aceptacion 6: es
// reemplazo, no adicion. El fallback loadFromSource de App.cpp es ESPEJO
// de este fichero (patron M1): m6_edits.py genera ambas cadenas desde el
// mismo contenido (sync por construccion, no copia a mano).
// Unidades normalizadas a radio terrestre = 1.0 (constantes del plan 9.1,
// sin convertir).
in vec3 vWorldPos;   // P1: mundo POST-escala — rd exacto

uniform vec3 u_sunDir;
uniform vec3 u_cameraPos;
uniform float u_intensity;   // slider 0.25-2 (plan 9.4, default 1.0)
uniform int u_lutMode;       // 0 = High, 1 = LUT, 2 = physical sky (DW.42)
uniform sampler2D u_lutTex;  // 256x64 GL_RG32F: (odR, odM) punto->sol (Atmosphere::init)

out vec4 fragColor;

// Constantes (UNIDADES R_tierra — no convertir). CRUZADAS con
// Atmosphere.cpp (bake de la LUT) y earth.frag (aerial perspective):
// mantener las tres copias sincronizadas.
const float PLANET_R = 1.0;
const float ATM_R    = 1.0255;               // tope ~162 km; = escala 1.0255f de App.cpp
const float H_R      = 8.5e-3;               // escala Rayleigh (8.5 km)
const float H_M      = 1.2e-2;               // escala Mie (12 km)
const vec3  BETA_R   = vec3(5.8, 13.5, 33.1) * 0.0105;   // m^-1 -> R_tierra
const float BETA_M   = 21.0 * 0.0105;
const float G_MIE    = 0.76;

const float PI = 3.14159265358979;

// P1: AMBOS radicales del rayo-esfera (el plan 9.1 daba el near — t de
// entrada; el far — t de salida de la atmosfera — es el que la marcha
// necesita).
float raySphereNear(vec3 ro, vec3 rd, float r) {
    float b = dot(ro, rd);
    float c = dot(ro, ro) - r * r;
    float h = b * b - c;
    if (h < 0.0) return -1.0;
    return -b - sqrt(h);
}
float raySphereFar(vec3 ro, vec3 rd, float r) {
    float b = dot(ro, rd);
    float c = dot(ro, ro) - r * r;
    float h = b * b - c;
    if (h < 0.0) return -1.0;
    return -b + sqrt(h);
}

// Extincion (plan 9.1): el 1.1 del Mie es calibracion de la demo. Misma
// formula en ambos tramos (sol->muestra y muestra->camara) y tambien tras
// el lookup de la LUT (que guarda od puros).
vec3 extinct(float odR, float odM) {
    return exp(-(BETA_R * odR + vec3(BETA_M * 1.1 * odM)));
}

// Fase Rayleigh (3/16pi)(1 + cos^2) y Mie Henyey-Greenstein (plan 9.1).
float phaseR(float c) { return (3.0 / (16.0 * PI)) * (1.0 + c * c); }
float phaseM(float c) {
    float g2 = G_MIE * G_MIE;
    return (1.0 - g2) / (4.0 * PI * pow(1.0 + g2 - 2.0 * G_MIE * c, 1.5));
}

void main() {
    vec3 sun = normalize(u_sunDir);
    vec3 ro = u_cameraPos;
    vec3 rd = normalize(vWorldPos - u_cameraPos);   // exacto (P1)

    // La camara orbita SIEMPRE fuera de ATM_R (clamp [1.5, 20] R_tierra):
    // tEnter > 0 para todo rayo que toca la cascara (hemisferio trasero,
    // ver Atmosphere::render).
    float tEnter = max(raySphereNear(ro, rd, ATM_R), 0.0);
    float tExit  = raySphereFar(ro, rd, ATM_R);
    if (tExit <= tEnter) { fragColor = vec4(0.0); return; }
    // El disco del planeta lo mata el depth test (Tierra dibujada antes con
    // depth write ON); el clip analitico es defensivo (plan 9.2).
    float tPlanet = raySphereNear(ro, rd, PLANET_R);
    if (tPlanet >= 0.0) tExit = min(tExit, tPlanet);
    if (tExit <= tEnter) { fragColor = vec4(0.0); return; }

    int steps = (u_lutMode == 2) ? 16 : ((u_lutMode == 1) ? 12 : 14);
    float dt = (tExit - tEnter) / float(steps);

    vec3 sumR = vec3(0.0);
    vec3 sumM = vec3(0.0);
    float odR = 0.0, odM = 0.0;   // profundidad optica camara->muestra

    for (int i = 0; i < steps; i++) {
        vec3 p = ro + rd * (tEnter + (float(i) + 0.5) * dt);
        float h = max(length(p) - PLANET_R, 0.0);
        float dR = exp(-h / H_R);
        float dM = exp(-h / H_M);
        odR += dR * dt;
        odM += dM * dt;

        // Sombra dura del planeta (el detalle que vende el atardecer): sin
        // luz directa si el rayo muestra->sol toca el planeta.
        if (raySphereNear(p, sun, PLANET_R) < 0.0) {
            float sunOdR = 0.0, sunOdM = 0.0;
            if (u_lutMode == 1 || u_lutMode == 2) {
                // LUT: mismos ejes que el bake de Atmosphere::init
                // (u = cos del cenit solar, v = altura normalizada).
                vec2 uv = vec2(dot(normalize(p), sun) * 0.5 + 0.5,
                               h / (ATM_R - PLANET_R));
                vec2 od = texture(u_lutTex, uv).rg;
                sunOdR = od.r;
                sunOdM = od.g;
            } else {
                // Marcha al sol: 5 muestras (plan 9.1) hasta salir de ATM_R.
                float tSun = max(raySphereFar(p, sun, ATM_R), 0.0);
                float ds = tSun / 5.0;
                for (int j = 0; j < 5; j++) {
                    vec3 q = p + sun * ((float(j) + 0.5) * ds);
                    float hq = max(length(q) - PLANET_R, 0.0);
                    sunOdR += exp(-hq / H_R) * ds;
                    sunOdM += exp(-hq / H_M) * ds;
                }
            }
            vec3 T = extinct(sunOdR, sunOdM) * extinct(odR, odM);
            sumR += T * (dR * dt);
            sumM += T * (dM * dt);
        }
    }

    float mu = dot(rd, sun);   // coseno del angulo de dispersion
    vec3 col = (sumR * BETA_R * phaseR(mu) + sumM * BETA_M * phaseM(mu))
               * u_intensity * 20.0;   // factor 20 calibrado en la demo (plan 9.1)
    // DW.42 V4: modo 2 = cielo fisico (multi-scatter PARAMETRICO declarado,
    // no Bruneton/Hillaire completo). Anade luz ambiental azul acorde
    // a la luminancia; con u_lutMode 0/1 la salida es byte-identica.
    if (u_lutMode == 2) {
        col += vec3(0.06, 0.10, 0.18) * dot(col, vec3(0.2126, 0.7152, 0.0722));
    }
    float lum = dot(col, vec3(0.2126, 0.7152, 0.0722));
    fragColor = vec4(col, lum);   // alpha = luminancia (plan 9.1)
}
)"
        );
    }

    if (!impl->bloomShader.load("shaders/bloom.vert", "shaders/bloom.frag")) {
        // M1: fallback en paralelo con shaders/bloom.frag (u_pass + soft-knee).
        impl->bloomShader.loadFromSource(
            "#version 400 core\n"
            "layout(location=0) in vec2 aPos;\n"
            "out vec2 vUV;\n"
            "void main(){ vUV = aPos * 0.5 + 0.5; gl_Position = vec4(aPos, 0.0, 1.0); }\n",
            "#version 400 core\n"
            "in vec2 vUV;\n"
            "uniform sampler2D u_texture;\n"
            "uniform vec2 u_direction;\n"
            "uniform vec2 u_resolution;\n"
            "uniform float u_threshold;\n"
            "uniform float u_intensity;\n"
            "uniform int u_pass;\n"
            "out vec4 fragColor;\n"
            "vec3 brightPass(vec3 c){\n"
            "  float l = dot(c, vec3(0.2126, 0.7152, 0.0722));\n"
            "  return c * smoothstep(u_threshold, u_threshold + 0.25, l);\n"
            "}\n"
            "void main(){\n"
            "  float wfar[24] = float[](\n"
            "    0.005501586, 0.01100317, 0.01650476, 0.02200634, 0.02750793, 0.03300952,\n"
            "    0.03094642, 0.02888332, 0.02682023, 0.02475713, 0.02269404, 0.02063094,\n"
            "    0.01872067, 0.0168104, 0.01490012, 0.01298985, 0.01107957, 0.0091693,\n"
            "    0.008099543, 0.007029786, 0.005960028, 0.004890271, 0.003820514, 0.002750756);\n"
            "  vec3 result = brightPass(texture(u_texture, vUV).rgb) * 0.227027;\n"
            "  vec2 texel = u_direction / u_resolution;\n"
            "  for(int k=1;k<=24;k++){\n"
            "    result += brightPass(texture(u_texture, vUV + texel * float(k)).rgb) * wfar[k-1];\n"
            "    result += brightPass(texture(u_texture, vUV - texel * float(k)).rgb) * wfar[k-1];\n"
            "  }\n"
            "  vec2 nt1 = texel * 2.1;\n"
            "  vec2 nt2 = texel * 4.2;\n"
            "  result += brightPass(texture(u_texture, vUV + nt1).rgb) * 0.10;\n"
            "  result += brightPass(texture(u_texture, vUV - nt1).rgb) * 0.10;\n"
            "  result += brightPass(texture(u_texture, vUV + nt2).rgb) * 0.06;\n"
            "  result += brightPass(texture(u_texture, vUV - nt2).rgb) * 0.06;\n"
            "  if(u_pass == 1) result *= u_intensity;\n"
            "  fragColor = vec4(result, 1.0);\n"
            "}\n"
        );
    }

    if (!impl->compositeShader.load("shaders/composite.vert", "shaders/composite.frag")) {
        // M1: fallback en paralelo con shaders/composite.frag (ACES + sRGB).
        impl->compositeShader.loadFromSource(
            "#version 400 core\n"
            "layout(location=0) in vec2 aPos;\n"
            "out vec2 vUV;\n"
            "void main(){ vUV = aPos * 0.5 + 0.5; gl_Position = vec4(aPos, 0.0, 1.0); }\n",
            R"(
#version 400 core
in vec2 vUV;
uniform sampler2D u_scene;
uniform sampler2D u_bloom;
uniform bool u_bloomEnabled;
uniform float u_bloomStrength;
uniform bool u_toneMap;
uniform float u_exposure;
uniform bool u_grade;             // DW.25 V5a: OFF por defecto
uniform float u_grain;
uniform float u_vignette;
uniform float u_ca;
uniform float u_time;
uniform vec2 u_resolution;
uniform bool u_lutEnabled;        // DW.27 V5b: OFF por defecto
uniform sampler3D u_lut3d;
uniform bool u_dofEnabled;        // DW.43 V6: OFF por defecto
uniform float u_dofStrength;      // pixeles, radial
out vec4 fragColor;

vec3 acesFilm(vec3 x) {
    // Aproximacion de Narkowicz, estandar en tiempo real.
    const float a = 2.51, b = 0.03, c = 2.43, d = 0.59, e = 0.14;
    return clamp((x * (a * x + b)) / (x * (c * x + d) + e), 0.0, 1.0);
}

// Misma cadena scene+bloom+ACES+sRGB que el camino base, para que la CA
// se aplique sobre color YA en LDR (nunca antes del tonemap).
vec3 gradeAt(vec2 uv) {
    vec3 col = texture(u_scene, uv).rgb;
    if (u_bloomEnabled) col += texture(u_bloom, uv).rgb * u_bloomStrength;
    if (u_toneMap) {
        col = acesFilm(col * u_exposure);
        col = pow(clamp(col, 0.0, 1.0), vec3(1.0 / 2.2));
    }
    return col;
}

void main() {
    vec3 scene = texture(u_scene, vUV).rgb;
    vec3 col = scene;
    if (u_bloomEnabled) {
        vec3 bloom = texture(u_bloom, vUV).rgb;
        // SUMA ADITIVA (no multiplicativa): añade glow real, no escala la escena.
        col += bloom * u_bloomStrength;
    }
    // Tonemapping sobre la SUMA (si se comprimieran por separado, el bloom
    // se saltaria la curva y seguiria quemando). Bypass exacto con u_toneMap.
    if (u_toneMap) {
        col = acesFilm(col * u_exposure);
        // M1: encode sRGB tras ACES. pow LOCAL (NO GL_FRAMEBUFFER_SRGB): el
        // pase categorico 3b y ImGui dibujan DESPUES del composite a pantalla
        // con colores ya pensados en sRGB; el flag global los romperia. Con
        // u_toneMap off el bypass sigue escribiendo lineal (exacto, para A/B).
        col = pow(clamp(col, 0.0, 1.0), vec3(1.0 / 2.2));
    }

    // DW.25 V5a: TODO en LDR, DESPUES del pow sRGB local. Con u_grade=false
    // no se ejecuta nada y la salida es funcionalmente identica al head b273f0e.
    if (u_grade) {
        if (u_ca > 0.0) {
            vec2 off = (vUV - 0.5) * u_ca;
            vec3 cR = gradeAt(vUV + off);
            vec3 cB = gradeAt(vUV - off);
            col.r = cR.r;
            col.b = cB.b;
        }
        if (u_vignette > 0.0) {
            float aspect = u_resolution.x / max(u_resolution.y, 1.0);
            float d = length((vUV - 0.5) * vec2(aspect, 1.0));
            col *= clamp(1.0 - u_vignette * smoothstep(0.35, 0.85, d), 0.0, 1.0);
        }
        if (u_grain > 0.0) {
            float n = fract(sin(dot(vUV * u_resolution + u_time,
                                    vec2(12.9898, 78.233))) * 43758.5453);
            col += (n - 0.5) * u_grain;
        }
        col = clamp(col, 0.0, 1.0);
    }

    // DW.43 V6: DOF APROXIMADO sin textura de profundidad (no existe en
    // el Framebuffer del proyecto) y sin historia de camara (DW.22 la
    // descarta al girar). Desenfoque RADIAL declarado, no depth-of-field
    // fisico; 4 taps, centro nitido. Solo se activa en modo tour/cine.
    if (u_dofEnabled && u_dofStrength > 0.0) {
        vec2 texel = 1.0 / u_resolution;
        vec2 dir = normalize(vUV - 0.5 + vec2(1e-5));
        vec2 off = dir * u_dofStrength * texel;
        vec2 perp = vec2(-off.y, off.x);
        vec3 blur = (texture(u_scene, vUV + off).rgb
                   + texture(u_scene, vUV - off).rgb
                   + texture(u_scene, vUV + perp).rgb
                   + texture(u_scene, vUV - perp).rgb) * 0.25;
        float w = smoothstep(0.2, 0.8, length(vUV - 0.5) * 2.0);
        col = mix(col, clamp(blur, 0.0, 1.0), w);
    }

    // DW.27 V5b: LUT 3D al FINAL de la cadena (ya en LDR). El mapeo a centro
    // de texel hace que la LUT identidad sea exacta: c -> (c*31+0.5)/32.
    if (u_lutEnabled) {
        col = texture(u_lut3d, clamp(col, 0.0, 1.0) * (31.0 / 32.0) + 0.5 / 32.0).rgb;
    }
    fragColor = vec4(col, 1.0);
}
)"
        );
    }

    // DW.27 V5b: shaders de la cascada mip (inline, sin ficheros externos).
    impl->bloomDownShader.loadFromSource(
        "#version 400 core\n"
        "layout(location=0) in vec2 aPos;\n"
        "out vec2 vUV;\n"
        "void main(){ vUV = aPos*0.5+0.5; gl_Position = vec4(aPos,0.0,1.0); }\n",
        "#version 400 core\n"
        "in vec2 vUV;\n"
        "uniform sampler2D u_texture;\n"
        "uniform vec2 u_texel;\n"
        "out vec4 fragColor;\n"
        "void main(){\n"
        "  vec3 c = texture(u_texture, vUV + u_texel*vec2(-0.5,-0.5)).rgb;\n"
        "  c += texture(u_texture, vUV + u_texel*vec2( 0.5,-0.5)).rgb;\n"
        "  c += texture(u_texture, vUV + u_texel*vec2(-0.5, 0.5)).rgb;\n"
        "  c += texture(u_texture, vUV + u_texel*vec2( 0.5, 0.5)).rgb;\n"
        "  fragColor = vec4(c*0.25, 1.0);\n"
        "}\n");
    impl->bloomUpShader.loadFromSource(
        "#version 400 core\n"
        "layout(location=0) in vec2 aPos;\n"
        "out vec2 vUV;\n"
        "void main(){ vUV = aPos*0.5+0.5; gl_Position = vec4(aPos,0.0,1.0); }\n",
        "#version 400 core\n"
        "in vec2 vUV;\n"
        "uniform sampler2D u_texture;\n"
        "uniform vec2 u_texel;\n"
        "out vec4 fragColor;\n"
        "void main(){\n"
        "  vec3 c = texture(u_texture, vUV + u_texel*vec2(-0.5,-0.5)).rgb;\n"
        "  c += texture(u_texture, vUV + u_texel*vec2( 0.5,-0.5)).rgb;\n"
        "  c += texture(u_texture, vUV + u_texel*vec2(-0.5, 0.5)).rgb;\n"
        "  c += texture(u_texture, vUV + u_texel*vec2( 0.5, 0.5)).rgb;\n"
        "  fragColor = vec4(c*0.25, 1.0);\n"
        "}\n");

    // DW.27 V5b: textura 3D procedural (identidad por defecto).
    glGenTextures(1, &impl->lut3dTexture);
    glBindTexture(GL_TEXTURE_3D, impl->lut3dTexture);
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_3D, 0);
    buildLut3dTexture(impl->lut3dTexture, impl->lutContrast,
                      impl->lutSaturation, impl->lutLift);

    // DW.22: shader de acumulacion (fallback inline si faltan los ficheros).
    if (!impl->temporalShader.load("shaders/temporal.vert", "shaders/temporal.frag")) {
        impl->temporalShader.loadFromSource(
            "#version 400 core\n"
            "layout(location=0) in vec2 aPos;\n"
            "out vec2 vUV;\n"
            "void main(){ vUV = aPos * 0.5 + 0.5; gl_Position = vec4(aPos, 0.0, 1.0); }\n",
            "#version 400 core\n"
            "in vec2 vUV;\n"
            "uniform sampler2D u_current;\n"
            "uniform sampler2D u_history;\n"
            "uniform float u_alpha;\n"
            "uniform vec2 u_texel;\n"
            "out vec4 fragColor;\n"
            "void main(){\n"
            "  vec3 cur = texture(u_current, vUV).rgb;\n"
            "  vec3 hist = texture(u_history, vUV).rgb;\n"
            "  fragColor = vec4(mix(hist, cur, u_alpha), 1.0);\n"
            "}\n");
    }

    if (!impl->godraysShader.load("shaders/godrays.vert", "shaders/godrays.frag")) {
        // M'-2: fallback en paralelo con shaders/godrays.frag (12 taps).
        fprintf(stderr, "Godrays shader failed, using fallback\n");
        impl->godraysShader.loadFromSource(
            "#version 400 core\n"
            "layout(location=0) in vec2 aPos;\n"
            "out vec2 vUV;\n"
            "void main(){ vUV = aPos * 0.5 + 0.5; gl_Position = vec4(aPos, 0.0, 1.0); }\n",
            "#version 400 core\n"
            "in vec2 vUV;\n"
            "uniform sampler2D u_scene;\n"
            "uniform vec2 u_sunUV;\n"
            "uniform vec3 u_sunColor;\n"
            "uniform float u_gain;\n"
            "uniform float u_decay;\n"
            "uniform float u_radius;\n"
            "uniform float u_falloffK;\n"
            "uniform float u_aspect;\n"
            "uniform mat4 u_invViewProj;\n"
            "uniform vec3 u_camPos;\n"
            "out vec4 fragColor;\n"
            "bool raySphere(vec3 ro, vec3 rd, float r, out float t0, out float t1){\n"
            "  float b = dot(ro, rd);\n"
            "  float c = dot(ro, ro) - r * r;\n"
            "  float disc = b * b - c;\n"
            "  if(disc < 0.0) return false;\n"
            "  float s = sqrt(disc);\n"
            "  t0 = -b - s; t1 = -b + s;\n"
            "  return true;\n"
            "}\n"
            "void main(){\n"
            "  vec3 base = texture(u_scene, vUV).rgb;\n"
            "  vec2 auv = vec2(vUV.x * u_aspect, vUV.y);\n"
            "  vec2 asun = vec2(u_sunUV.x * u_aspect, u_sunUV.y);\n"
            "  vec2 d = asun - auv;\n"
            "  float L = length(d);\n"
            "  float fall = 1.0 / (1.0 + u_falloffK * L);\n"
            "  vec3 rays = vec3(0.0);\n"
            "  if(L > 1e-5){\n"
            "    vec2 dir = d / L;\n"
            "    float stepLen = min(L, u_radius) / 11.0;\n"
            "    for(int i=0;i<12;i++){\n"
            "      vec2 auvTap = auv + dir * (stepLen * float(i));\n"
            "      vec2 tapUV = vec2(auvTap.x / u_aspect, auvTap.y);\n"
            "      vec4 clip = vec4(tapUV * 2.0 - 1.0, 1.0, 1.0);\n"
            "      vec4 world = u_invViewProj * clip;\n"
            "      vec3 tdir = normalize(world.xyz / world.w - u_camPos);\n"
            "      float t0, t1;\n"
            "      float mask = 1.0;\n"
            "      if(raySphere(u_camPos, tdir, 1.0, t0, t1) && t1 > 1e-4) mask = 0.0;\n"
            "      rays += u_sunColor * (pow(u_decay, float(i)) * mask);\n"
            "    }\n"
            "  }\n"
            "  fragColor = vec4(base + u_gain * fall * rays, 1.0);\n"
            "}\n"
        );
    }

    // Globe
    impl->earth.init();
    impl->stars.init();
    impl->atmosphere.init();
    impl->terminator.init();
    // FIX aro blanco: el shader del terminador nunca se cargaba (programa 0 ->
    // el driver dibujaba la linea en fijo = blanca). Cargar siempre + fallback.
    if (!impl->terminatorShader.load("shaders/terminator.vert", "shaders/terminator.frag")) {
        fprintf(stderr, "Terminator shader failed, using fallback\n");
        impl->terminatorShader.loadFromSource(
            "#version 400 core\n"
            "layout(location=0) in vec3 aPos;\n"
            "uniform mat4 u_model, u_view, u_projection;\n"
            "void main(){ gl_Position = u_projection * u_view * u_model * vec4(aPos, 1.0); }\n",
            "#version 400 core\n"
            "out vec4 fragColor;\n"
            "void main(){ fragColor = vec4(0.80, 0.38, 0.12, 0.18); }\n"
        );
    }

    // Ionosphere (capas vacias: el hilo worker las rellena al llegar datos).
    impl->tecLayer.init();
    impl->dataManager.init();
    // Outer shell: misma rejilla, +0.025 de radio, inferno tenue (isosuperficie anidada).
    impl->shellLayer.init();
    impl->shellLayer.setColormap("inferno");
    impl->shellLayer.setAltitude(300.0f / 6371.0f + 0.025f);
    impl->shellLayer.setOpacity(0.45f);
    impl->shellLayer.setVisible(true);
    impl->tecLayer.setVisible(true);           // sincronizar el toggle con el checkbox inicial (App.cpp L524)
    impl->tecLayer.setAltitude(300.0f / 6371.0f);  // arrancar a 300 km (radio ~1.047), no pegado a 1.02
    applyRelief();
    // Cleanup orphan .tmp* files before starting threads.
    teccache::cleanupTmpFiles(paths::cacheRootString(), 0.0);
    // Precarga del historico GloTEC (indice recuperado): ventana 72 h en
    // background para que el replay tenga pasado real al instante.
    {
        App* self = this;
        // M0.2: hilo joinable (shutdown lo espera) + chequeos contra
        // shutdownRequested: cerrar durante la espera nunca bloquea >~1 s aqui.
        impl->histPreloadThread = std::thread([self]() {
            // Esperar al primer TEC vivo (max 180 s) para no competir con el
            // arranque; sin red se omite la precarga (el replay queda en sesion).
            for (int i = 0; i < 180 && !self->impl->liveTecArrived.load()
                             && !self->impl->shutdownRequested.load(); i++)
                std::this_thread::sleep_for(std::chrono::seconds(1));
            if (!self->impl->liveTecArrived.load() || self->impl->shutdownRequested.load())
                return;

            // Initial backfill
            self->impl->histLoading.store(true);
            self->impl->histNetBytes.store(0);   // MB reales de esta pasada
            GloTecAdapter loader;   // instancia propia: sin estado compartido
            loader.setGridSize(72, 72);
            loader.setStopFlag(&self->impl->shutdownRequested);
            // C1b/medido: el indicador muestra los bytes de red REALES de
            // este backfill (los frames de cache no suman).
            loader.setNetBytesSink(&self->impl->histNetBytes);
            std::vector<GloTecFrame> idx;
            if (loader.fetchIndex(idx)) {
                // C1b: la precarga es un backfill planificado (glotbf::run):
                // horizonte = profundidad elegida, ritmo ~1 req/s, paradas por
                // 404/429/5xx y stop flag. Antes era un bucle sin pausa de
                // hasta 432 GET en rafaga.
                std::vector<double> cachedEp;
                {
                    std::lock_guard<std::mutex> tlk(self->impl->tecHistMutex);
                    for (const auto& f : self->impl->tecHist)
                        cachedEp.push_back(f.timestamp);
                }
                const double nowPre = (double)std::time(nullptr);
                const int depth = glotbf::kDepth72h;
                std::vector<glotbf::IndexFrame> pure;
                pure.reserve(idx.size());
                for (const auto& e : idx) pure.push_back({e.url, e.timeUtc});
                const std::vector<glotbf::IndexFrame> todo =
                    glotbf::plan(pure, cachedEp, nowPre, depth);
                self->impl->histDone.store(0);
                self->impl->histTotal.store((int)todo.size());
                GloTecAdapter::BackfillStats st;
                // Mismo mutex que el worker: el backfill grande del arranque
                // no puede entrelazarse con fetchTEC del worker (el worker
                // salta el pase con try_lock mientras esto dura).
                {
                    std::lock_guard<std::mutex> dlk(self->impl->tecDownloadMutex);
                    loader.backfillFrom(idx, cachedEp, nowPre, depth,
                        [self](const GridData& fr, double ts) {
                            self->pushHistoryFrame(fr, ts, false);
                            self->impl->histDone.fetch_add(1);
                        }, nullptr, &st);
                }
                printf("[App] History preload: %d cached + %d fetched (%d planned, depth %d, %.1f MB red)\n",
                       st.cached, st.stored, st.planned, depth,
                       (double)self->impl->histNetBytes.load() / (1024.0 * 1024.0));
            }
            self->impl->histLoading.store(false);

            // Periodic backfill and cleanup.
            while (true) {
                // Espera el proximo ciclo — con PLAZO de 1 h SIEMPRE (commit
                // anterior lo perdio: el ciclo no corria nunca sin cambio de
                // profundidad, y el hueco tras una suspension no se rellenaba).
                // Re-chequeo max 1 s para el cierre; ya no hay notify de
                // profundidad (DW.17: el selector desaparece).
                const bool runCycle = periodicwait::waitNextCycle(
                    3600.0,
                    [self]() { return self->impl->shutdownRequested.load(); },
                    [self]() { return self->impl->tecDepthSlots.load(); },
                    []() {
                        std::this_thread::sleep_for(std::chrono::seconds(1));
                    },
                    []() {
                        // Reloj de PARED (system_clock, no steady): el equipo
                        // suspendido suele no contar tiempo en steady, y el
                        // proposito de este bucle es rellenar los huecos de
                        // suspension — tras un salto del reloj de pared el
                        // plazo expira al instante. NTP hacia atras: solo
                        // espera un poco mas (aceptable).
                        return std::chrono::duration<double>(
                                   std::chrono::system_clock::now()
                                       .time_since_epoch()).count();
                    });
                if (!runCycle)
                    break;
                if (self->impl->shutdownRequested.load())
                    break;

                // Periodic backfill: fill suspension holes in the last
                // `tecDepthSlots` window. Sin contadores de UI (histLoading/
                // histDone quedan quietos para no ensuciar el historial del
                // arranque).
                const int depth = glotbf::kDepth72h;
                // Mismo mutex largo que la precarga inicial: serializa con el
                // worker, que salta el pase con try_lock mientras esto dura.
                std::lock_guard<std::mutex> dlk(self->impl->tecDownloadMutex);
                GloTecAdapter loaderPeriodic;   // instancia propia, sin estado
                loaderPeriodic.setGridSize(72, 72);
                loaderPeriodic.setStopFlag(&self->impl->shutdownRequested);
                // Medido: la cuota de red real tambien se suma en el periodic
                // (el indicador no lo muestra: histLoading sigue false).
                loaderPeriodic.setNetBytesSink(&self->impl->histNetBytes);
                std::vector<GloTecFrame> idxPeriodic;
                if (loaderPeriodic.fetchIndex(idxPeriodic)) {
                    std::vector<double> cachedEp;
                    {
                        std::lock_guard<std::mutex> tlk(self->impl->tecHistMutex);
                        for (const auto& f : self->impl->tecHist)
                            cachedEp.push_back(f.timestamp);
                    }
                    const double nowPer = (double)std::time(nullptr);
                    // Sin plan() aparte: backfillFrom planifica por dentro (y
                    // reporta st.planned); el `todo` de aqui no se usaba
                    // (warning con -Wall) y solo gastaba CPU.
                    GloTecAdapter::BackfillStats st;
                    loaderPeriodic.backfillFrom(idxPeriodic, cachedEp, nowPer, depth,
                        [self](const GridData& fr, double ts) {
                            self->pushHistoryFrame(fr, ts, false);
                        }, nullptr, &st);
                    if (st.stored > 0) {
                        printf("[App] Periodic backfill: stored %d frames (planned %d, depth %d)\n",
                               st.stored, st.planned, depth);
                    }
                }

                // Cleanup .tmp* files in the cache directory
                teccache::cleanupTmpFiles(paths::cacheRootString(), 300.0);
            }
        });
    }

    // GIRO ionosondas (Fase 3): el catalogo tambien va en background para no
    // congelar el arranque (30 s de timeout en el peor caso).
    impl->giro.init();   // solo curl_global_init + printf (sin red)
    impl->ionosondeLayer.init();
    impl->hfTrace.init();   // M8: shader hftrace (archivo + fallback) + VAO/VBO
    impl->ionosondeLayer.setVisible(true);
    impl->ionosondeLayer.setHeightOffset(320.0f / 6371.0f);
    impl->ionosondeLayer.setPointSize(11.0f);
    {
        App* self = this;
        // M0.2: hilo joinable (shutdown lo espera); el pre-chequeo evita
        // EMPEZAR un fetch durante el cierre (un fetch en vuelo se espera,
        // acotado por el timeout interno de curl).
        impl->catalogPreloadThread = std::thread([self]() {
            // Release-prep: reintento visible (antes 1x silencioso al arranque).
            for (int a = 0; a < 3 && !self->impl->shutdownRequested.load(); a++) {
                if (self->impl->giro.fetchCatalog()) {
                    self->impl->catalogReady.store(true);
                    break;
                }
                printf("[GiroAdapter] catalog attempt %d/3 failed\n", a + 1);
                for (int s = 0; s < 5 && !self->impl->shutdownRequested.load(); s++)
                    std::this_thread::sleep_for(std::chrono::seconds(1));
            }
            self->impl->catalogDone.store(true);   // M4R-A: catalogo intentado (exito o fallo)
        });
    }

    // M-IRTAM-F2 (P4, F2-R2): backfill gambit-coeffs en background (foF2+hmF2).
    // Hilo propio joinable (molde M0.2): el pase worker va a 300 s y el
    // backfill frio necesita ritmo de gate (1 req/15 s ~= 48 min UNA vez).
    // Steady: rechequeo cada 300 s (nace ~1 slot/ciclo, natural <= 2).
    // P1b (flip aditivo, F2-R2 cond. 1-2): si el cache P2 tiene buckets
    // frescos foF2+hmF2 con TOV COMUN, se evalua a malla 46x45 y se publica
    // valid=true; si no, valid=false (comportamiento P4 honesto intacto).
    // Sin cirugia de tipos ni wiring: solo relleno + valid.
    {
        App* self = this;
        impl->irtamBackfillThread = std::thread([self]() {
            irtamfetch::IrtamCoeffAdapter irt;  // instancia propia del hilo; cache = raiz global (Paths.h)
            irt.init();  // solo curl_global_init + printf (sin red)
            auto publish = [&]() {
                auto b = std::make_shared<irtamfetch::IrtamBundle>();
                b->dataEpoch = irt.freshestTov();
                b->valid = false;  // P4: sin dato no se dibuja (F2-R2)
                b->error = irt.getErrorMessage();
                // P1b: intento de flip aditivo (mismo TOV en ambos params).
                do {
                    const irtamccache::ScanResult sc =
                        irtamccache::loadCached(paths::cacheRootString());
                    if (sc.buckets.empty()) break;
                    // TOV comun mas fresca: interseccion foF2 x hmF2.
                    double tovF = 0.0, tovH = 0.0;
                    const irtamccache::Bucket* bF = nullptr;
                    const irtamccache::Bucket* bH = nullptr;
                    for (const auto& bk : sc.buckets) {
                        if (bk.param == "fof2" && bk.tovEpoch > tovF) {
                            tovF = bk.tovEpoch;
                            bF = &bk;
                        } else if (bk.param == "hmf2" && bk.tovEpoch > tovH) {
                            tovH = bk.tovEpoch;
                            bH = &bk;
                        }
                    }
                    if (!bF || !bH || tovF <= 0.0 || tovF != tovH) break;
                    irtamcoeff::Message mf, mh;
                    std::string err;
                    if (!irtamcoeff::parseMessage(
                            std::string(bF->bytes.begin(), bF->bytes.end()),
                            mf, err) ||
                        !irtamcoeff::isStandardBasis(mf.header))
                        break;
                    if (!irtamcoeff::parseMessage(
                            std::string(bH->bytes.begin(), bH->bytes.end()),
                            mh, err) ||
                        !irtamcoeff::isStandardBasis(mh.header))
                        break;
                    const double tov = mf.header.tovEpoch;
                    const long long day = (long long)std::floor(tov / 86400.0);
                    const double sod = tov - (double)day * 86400.0;
                    const float tovHour = (float)(sod / 3600.0);
                    const double ryear = irtameval::decimalYearForTov(tov);
                    std::vector<float> gF, gH;
                    if (!irtameval::evalGrid(mf.coeffs, ryear, tovHour,
                                             tovHour, gF))
                        break;
                    if (!irtameval::evalGrid(mh.coeffs, ryear, tovHour,
                                             tovHour, gH))
                        break;
                    b->foF2.width = irtameval::kGridW;
                    b->foF2.height = irtameval::kGridH;
                    b->foF2.values = std::move(gF);
                    b->foF2.timestamp = tov;
                    b->foF2.valid = true;
                    b->hmF2.width = irtameval::kGridW;
                    b->hmF2.height = irtameval::kGridH;
                    b->hmF2.values = std::move(gH);
                    b->hmF2.timestamp = tov;
                    b->hmF2.valid = true;
                    b->dataEpoch = tov;
                    b->valid = true;
                    b->error.clear();
                } while (false);
                // F2-B0B1-R1 Q2 (gate por parejas, aditivo): par B0xB1 con el
                // mismo shape. TOV-comun propio (tovB0 == tovB1); si falla o
                // desincroniza, b0/b1 quedan ausentes y el bundle PUBLICA
                // igual con el par F/H (valid/dataEpoch: solo F/H, Q1).
                // El bloque F/H de arriba ni se toca.
                do {
                    const double tovBB = irtamccache::commonTovEpoch(
                        irtamccache::loadCached(paths::cacheRootString()).buckets, "b0", "b1");
                    if (tovBB <= 0.0) break;
                    const irtamccache::ScanResult scB =
                        irtamccache::loadCached(paths::cacheRootString());
                    const irtamccache::Bucket* b0 = nullptr;
                    const irtamccache::Bucket* b1 = nullptr;
                    for (const auto& bk : scB.buckets) {
                        if (bk.param == "b0" && bk.tovEpoch == tovBB) b0 = &bk;
                        if (bk.param == "b1" && bk.tovEpoch == tovBB) b1 = &bk;
                    }
                    if (!b0 || !b1) break;
                    irtamcoeff::Message m0, m1;
                    std::string errB;
                    if (!irtamcoeff::parseMessage(
                            std::string(b0->bytes.begin(), b0->bytes.end()),
                            m0, errB) ||
                        !irtamcoeff::parseMessage(
                            std::string(b1->bytes.begin(), b1->bytes.end()),
                            m1, errB))
                        break;
                    const double ryearB =
                        irtameval::decimalYearForTov(tovBB);
                    const long long dayB =
                        (long long)std::floor(tovBB / 86400.0);
                    const float tovHourB =
                        (float)((tovBB - (double)dayB * 86400.0) / 3600.0);
                    GridData g0, g1;
                    // evalPairGrids exige basis standard + mismo TOV (Q2).
                    if (!irtameval::evalPairGrids(m0, m1, ryearB, tovHourB,
                                                 tovHourB, g0, g1))
                        break;
                    b->b0 = std::move(g0);
                    b->b1 = std::move(g1);
                } while (false);
                { std::lock_guard<std::mutex> lk(self->impl->bundleMutex); self->impl->irtam = b; }
                // M-prov-matrix: fila IRTAM gambit (1 fila del hilo irtam).
                provstatus::Snapshot sn;
                sn.id = provstatus::PROV_IRTAM;
                sn.hasData = b->valid;
                sn.dataEpoch = b->dataEpoch;
                sn.data = b->valid ? irtamstate::formatTovShort(b->dataEpoch) : "";
                sn.error = b->error;
                { std::lock_guard<std::mutex> lk(self->impl->bundleMutex); self->impl->provBoard[provstatus::PROV_IRTAM] = sn; }
            };
            auto sleepIntr = [&](int ms100) {
                for (int i = 0; i < ms100 && !self->impl->shutdownRequested.load(); i++)
                    std::this_thread::sleep_for(std::chrono::milliseconds(100));
            };
            publish();
            for (;;) {
                if (self->impl->shutdownRequested.load()) break;
                const double now = (double)std::time(nullptr);
                const std::vector<irtamfetch::FetchTarget> targets =
                    irt.planBackfill(now);
                if (targets.empty()) { sleepIntr(3000); continue; }  // steady: 300 s
                if (irt.fetchOnce(targets.front())) publish();
                else {
                    publish();
                    sleepIntr(50);  // gate o fallo: reintento en ~5 s (sin burst, C1)
                }
            }
        });
    }
    // M-irtam-replay-024 (ruling R2 PERF): worker asincrono dueño del
    // muestreo IRTAM al epoch (precedentes irtamBackfillThread P4 / sdoKick
    // M11). El render NUNCA muestrea: postea peticion idempotente y consume
    // la ultima muestra lista (handoff corto). En miss se pinta lo anterior.
    {
        App* self = this;
        impl->irtamSampleThread = std::thread([self]() {
            for (;;) {
                int pk = -1;
                long long slot = -1;
                double epoch = 0.0;
                {
                    std::lock_guard<std::mutex> lk(self->impl->irtamSampleMutex);
                    if (self->impl->shutdownRequested.load()) break;
                    if (!self->impl->irtamSampleReq_.pending) {
                        self->impl->irtamSampleBusy.store(false);
                    } else {
                        pk = self->impl->irtamSampleReq_.pairKind;
                        slot = self->impl->irtamSampleReq_.epochSlot;
                        epoch = self->impl->irtamSampleReq_.epoch;
                        self->impl->irtamSampleReq_.pending = false;
                        self->impl->irtamSampleBusy.store(true);
                    }
                }
                if (pk < 0) {
                    std::this_thread::sleep_for(
                        std::chrono::milliseconds(50));
                    continue;
                }
                // M-irtam-replay-028: el worker entrega el BRACKET (endpoints);
                // el render interpola por cursor (simetria TEC).
                if (self->sampleIrtamBracketWorker(pk, epoch, slot)) {
                    std::lock_guard<std::mutex> lk(self->impl->irtamSampleMutex);
                    self->impl->irtamSampleBusy.store(false);
                } else {
                    // Fallo del par: se conserva la muestra anterior
                    // (ausente honesto, heredado Q2-B0B1).
                    std::lock_guard<std::mutex> lk(self->impl->irtamSampleMutex);
                    self->impl->irtamSampleBusy.store(false);
                }
            }
        });
    }
    impl->dias.init();
    impl->dias.fetchAsync((double)std::time(nullptr));  // complemento EU en background
    impl->kc2g.init();   // M4R-A: failover (solo curl_global_init + printf)

    // Viento solar (Fase 4): capa de flechas 3D (datos via worker).
    impl->solarWindLayer.init();
    impl->solarWindLayer.setHeightOffset(0.02f);     // justo sobre la superficie
    impl->solarWindLayer.setArrowScale(1.0f);

    // Propagacion HF + Faraday (Fase 5): capa de vectores 3D (datos via worker).
    impl->faradayLayer.init();
    impl->faradayLayer.setHeightOffset(0.03f);
    impl->faradayLayer.setScale(1.0f);

    // Volumen Ne(h) real (raymarching; se rellena en update cada ~5 s).
    impl->volumeLayer.init();
    impl->volumeLayer.setColormap("viridis");
    impl->volumeLayer.setOpacityScale(1.0f);
    impl->volumeLayer.setVisible(false);
    // Cascaras derivadas (Fase 2/3): arrancan ocultas, se rellenan con el volumen.
    impl->peakShell.init();
    impl->peakShell.setColormap("plasma");
    impl->peakShell.setAltitude(0.0f);   // manda la geometria (hm real)
    impl->peakShell.setOpacity(0.9f);
    impl->peakShell.setVisible(false);
    impl->tecColShell.init();
    impl->tecColShell.setColormap("viridis");
    impl->tecColShell.setAltitude(0.0f);   // geometria plana a 300 km
    impl->tecColShell.setOpacity(0.7f);
    impl->tecColShell.setVisible(false);
    // Cortina QTH-DX (se rellena al haber volumen + pin + hover).
    impl->sliceLayer.init();
    impl->sliceLayer.setVisible(false);

    // Anillos de referencia E/F1/F2 (ocultos por defecto).
    impl->refShells.init();
    impl->refShells.setVisible(false);

    // Capas geospace del port web (ocultas por defecto).
    impl->geospace.init();
    impl->geospace.setDstRingVisible(false);
    impl->geospace.setElectrojetVisible(false);
    impl->geospace.setGreylineVisible(false);

    // Lote 2 del port web (ocultas por defecto).
    impl->magnetosphere.init();
    impl->magnetosphere.setVisible(false);
    impl->magnetosphere.setThickLines(impl->thickFieldLines);
    impl->magnetosphere.setFieldLineV2(impl->magnetosphereFieldLineV2);
    impl->magnetosphere.setMouthFunnel(impl->magnetosphereMouthFunnel);
    impl->swRiver.init();
    impl->swRiver.setVisible(false);
    impl->swRiver.setInstanced(impl->instancedParticles);
    impl->swRiver.setTransformFeedback(impl->tfSimulation);
    impl->swRiver.setWindStateMode(impl->windStateMode);
    impl->vanAllen.init();
    impl->vanAllen.setVisible(false);
    impl->westFord.init();
    impl->westFord.setVisible(false);

    // Lote 3: adaptadores de red + capas (ocultas por defecto). La raiz del
    // cache ya esta fijada (primera instruccion de init, arriba).
    impl->wsprAdapter.init();
    impl->cmeAdapter.init();
    impl->stormAdapter.init();
    // Lote 4: adaptador de imagenes solares (restaura cache si existe) y de
    // fulguraciones DONKI (sin cache hasta el primer fetch).
    impl->flareAdapter.init();
    impl->rbeAdapter.init();   // Lote 5C: catalogo RBE (cache si existe)
    impl->aeAdapter.init();    // Lote 5A: AE real de Kyoto (cache si existe)
    impl->solImages.init();
    // Lote 5: Voyager (Horizons) con cache de 6 h si existe.
    impl->voyagerAdapter.init();
    // Lote 4A: catalogo TLE (cache en disco si existe) + capa de satelites.
    impl->satAdapter.init();
    impl->satLayer.init();
    impl->wsprArcs.init();
    impl->wsprArcs.setVisible(false);
    impl->cme.init();
    impl->cme.setVisible(false);
    impl->whistlers.init();
    impl->whistlers.setVisible(false);

    // Ovalo auroral (NOAA Ovation): overlay verde (datos via worker).
    impl->auroraLayer.init();
    impl->auroraCurtains.init();
    impl->auroraCurtains.setVisible(impl->auroraCurtainsEnabled);
    impl->lowerLayers.init();
    impl->midLayers.init();
    impl->helio.init();
    impl->helioProbes.init();
    impl->auroraLayer.setColormap("aurora");
    impl->auroraLayer.setAltitude(110.0f / 6371.0f);  // ~110 km, bajo la capa TEC
    impl->auroraLayer.setOpacity(0.85f);
    impl->auroraLayer.setVisible(true);

    // Perfil directo del Ebre (FTP SAO, EB040) en background: no bloquea el
    // arranque aunque el firewall corte el canal de datos FTP.
    impl->ebro.init();
    impl->ebro.fetchAsync((double)std::time(nullptr));

    // Hilo worker de red: indices + TEC + viento + aurora + propagacion.
    // El arranque ya no espera a la red (pantalla de carga con progreso).
    impl->volThread = std::thread(&App::volumeWorker, this);
    impl->fetchThread = std::thread(&App::fetchWorker, this);

    // Framebuffers (M1: la escena con MSAA persistible; bloom sin MSAA:
    // post-proceso sobre quads, no hay geometria que se aliese).
    const int msaaUsedAtInit = impl->msaaSamples;
    impl->sceneFBO.init(winW, winH, impl->msaaSamples);
    impl->bloomFBO[0].init(winW / 2, winH / 2);
    impl->bloomFBO[1].init(winW / 2, winH / 2);
    for (int i = 0; i < 3; ++i) {
        const int div = 4 << i;   // 1/4, 1/8, 1/16
        impl->bloomMipFBO[i].init(std::max(1, winW / div), std::max(1, winH / div));
    }
    impl->compFBO.init(winW, winH);   // M'-2: composite con god rays ON
    impl->histFBO[0].init(winW, winH);  // DW.22: historia temporal
    impl->histFBO[1].init(winW, winH);

    // Fullscreen quad for post-processing (bloom, composite)
    float quadVerts[] = {
        -1.0f, -1.0f,  0.0f, 0.0f,
         1.0f, -1.0f,  1.0f, 0.0f,
         1.0f,  1.0f,  1.0f, 1.0f,
        -1.0f, -1.0f,  0.0f, 0.0f,
         1.0f,  1.0f,  1.0f, 1.0f,
        -1.0f,  1.0f,  0.0f, 1.0f,
    };
    glGenVertexArrays(1, &impl->quadVAO);
    glGenBuffers(1, &impl->quadVBO);
    glBindVertexArray(impl->quadVAO);
    glBindBuffer(GL_ARRAY_BUFFER, impl->quadVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quadVerts), quadVerts, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glBindVertexArray(0);

    // Set scroll callback once (respeta la UI: sobre paneles, la rueda es de ImGui).
    glfwSetWindowUserPointer(window, this);
    glfwSetScrollCallback(window, [](GLFWwindow* w, double xoffset, double sy) {
        ImGui_ImplGlfw_ScrollCallback(w, xoffset, sy);   // la rueda llega a ImGui (scroll UI)
        auto* self = static_cast<App*>(glfwGetWindowUserPointer(w));
        if (!self) return;
        if (ImGui::GetIO().WantCaptureMouse) return;  // encima de la UI: no zoom
        self->impl->camera.distance -= (float)sy * 0.2f;
    });

    impl->updateSunDirection((double)std::time(nullptr));

    // Persistencia GUI: aplicar settings.cfg si existe (visibilidades,
    // variables, sliders, camara) y refrescar las capas en consecuencia.
    loadSettings();
    // E3: base del autosave (no reescribir al arrancar si nada cambia).
    impl->lastSavedSettings = serializeSettings();
    restoreTecCache();  // M10: anillo + bundle desde disco antes del worker
    restoreKc2gCache();  // FASE B (P2): historia kc2g desde disco antes del worker
    // M1: settings.cfg puede pedir otro MSAA (la carga corre tras el primer
    // init de FBOs): un recreate unico si difiere del usado arriba.
    if (impl->msaaSamples != msaaUsedAtInit)
        recreateRenderTargets(winW, winH);
    impl->tecLayer.setVisible(impl->tecVisible);
    impl->tecLayer.setOpacity(impl->tecOpacity);
    applyAltitudes();
    impl->shellLayer.setOpacity(impl->shellOpacity);
    {
        static const char* autoCM[4] = { "viridis", "inferno", "plasma", "turbo" };
        impl->shellLayer.setColormap(autoCM[impl->shellColormap & 3]);
    }    impl->ionosondeLayer.setVisible(impl->giroStationsVisible);
    impl->ionosondeLayer.setMode(impl->giroMode);
    impl->ionosondeLayer.setPointSize(impl->giroPointSize);
    impl->solarWindLayer.setVisible(impl->swArrowsVisible);
    impl->solarWindLayer.setArrowScale(impl->swArrowScale);
    impl->faradayLayer.setVisible(impl->faradayVisible);
    impl->faradayLayer.setScale(impl->faradayScale);
    impl->auroraLayer.setVisible(impl->auroraVisible);
    impl->auroraCurtains.setVisible(impl->auroraCurtainsEnabled);
    impl->auroraLayer.setOpacity(impl->aurOpacity);
    impl->volumeLayer.setVisible(impl->volumeVisible);
    impl->volumeLayer.setOpacityScale(impl->volumeOpacity);
    impl->volumeLayer.setColorMode(impl->volumeMode);
    impl->volumeLayer.setIsoBands(impl->isoBands);
    impl->volumeLayer.setExplode(impl->explodeFactor);
    impl->refShells.setExplode(impl->explodeFactor);
    impl->peakShell.setVisible(impl->peakShellVisible);
    impl->tecColShell.setVisible(impl->tecColVisible);
    impl->sliceLayer.setVisible(impl->sliceOn);
    impl->refShells.setVisible(impl->refShellsVisible);
    impl->geospace.setDstRingVisible(impl->dstRingVisible);
    impl->geospace.setElectrojetVisible(impl->electrojetVisible);
    impl->geospace.setGreylineVisible(impl->greylineVisible);
    impl->magnetosphere.setVisible(impl->magnetosphereVisible);
    impl->swRiver.setVisible(impl->swRiverVisible);
    impl->vanAllen.setVisible(impl->vanAllenVisible);
    impl->westFord.setVisible(impl->westFordVisible);
    impl->wsprArcs.setVisible(impl->wsprVisible);
    impl->cme.setVisible(impl->cmeVisible);
    impl->whistlers.setVisible(impl->whistlerVisible);
    impl->satLayer.setVisible(impl->satVisible);
    applyColorLayer();
    applyRelief();
    applyAltitudes();
    impl->volumeLayer.setExplode(impl->explodeFactor);
    impl->refShells.setExplode(impl->explodeFactor);

    printf("[OK] All initialized\n");
    return true;
}

// M0.1: recrear los recursos GL dependientes del tamaño. Se llama desde el
// bucle de frames (resize diferido) y desde la UI de render (cambio de MSAA):
// siempre en hilo principal con contexto actual. M1: recrea tambien los
// targets MSAA/resolve del sceneFBO — sigue siendo el UNICO punto de recreacion.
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
static void doExportFrame(int mapVariable, const GridData& grid, int w, int h) {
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
    // S-4 tour (T): toggle con reinicio a t=0; cualquier click fuera de la UI
    // aborta (la camara se queda donde esta: salida sin salto por continuidad).
    bool tDown = glfwGetKey(window, GLFW_KEY_T) == GLFW_PRESS;
    if (tDown && !impl->tPrev) {
        impl->tourOn = !impl->tourOn;
        if (impl->tourOn) {
            impl->tourT = 0.0f;
            snprintf(impl->hintMsg, sizeof(impl->hintMsg), "TOUR ON - press T or click to exit");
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
            const bool ready = impl->tecLayer.getGrid().valid;
            impl->tourT = tour::advance(impl->tourT, deltaTime, ready);
            const tour::State st = tour::eval(impl->tourT);
            impl->camera.rotateY = st.ry;
            impl->camera.distance = st.dist;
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
        impl->camera.rotateY += dx * 0.005f;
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
static GridData s4OperativeGrid(const std::vector<StationSample>& samples, int var,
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
            hfIn.noData = !impl->hfCircuitFresh;   // DW.16: ruta gris sin dato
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
    if (dw.available) {
        const int dm = (int)(dw.travelSec / 60.0);
        if (dm != lastDelayMin) {
            lastDelayMin = dm;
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
struct SatGroupPreset {
    const char* label;
    const char* keys;
};
const SatGroupPreset kSatGroupPresets[] = {
    {"Amateur + stations", "amateur,stations"},
    {"Amateur", "amateur"},
    {"Stations", "stations"},
    {"Weather", "weather"},
    {"GPS", "gps-ops"},
    {"Science", "science"},
    {"Active (large download)", "active"},
};
constexpr int kSatGroupPresetCount =
    (int)(sizeof(kSatGroupPresets) / sizeof(kSatGroupPresets[0]));

std::vector<std::string> splitGroups(const std::string& csv) {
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

// C2b: inversa de splitGroups sobre las claves YA SANEADAS del adaptador.
std::string joinGroups(const std::vector<std::string>& keys) {
    std::string out;
    for (const std::string& k : keys) {
        if (!out.empty()) out += ',';
        out += k;
    }
    return out;
}

}  // namespace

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
    // Cache configurable: persistir SOLO si difiere del defecto ("cache");
    // guardar siempre congelaria el defecto en los cfg existentes si cambiara.
    if (paths::cacheRootString() != "cache")
        emit("cacheDir %s\n", paths::cacheRootString().c_str());
    emit("hfTraceVisible %d\n", impl->hfTraceVisible ? 1 : 0);   // M8 (plan 11.4)
    emit("hfFreqMHz %g\n", (double)impl->hfFreqMHz);
    emit("sunVisible %d\n", impl->sunVisible ? 1 : 0);   // M11
    emit("sunProduct %d\n", impl->sunProduct);   // M11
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
    emit("tecCacheEnabled %d\n", impl->tecCacheEnabled ? 1 : 0);   // M10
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

void App::loadSettings() {
    const std::string cfgPath = settings::settingsPath();
    FILE* f = fopen(cfgPath.c_str(), "r");
    std::string dirBuf;   // raiz del cache (Paths.h): ruta con espacios posibles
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
    char key[64];
    double v;
    auto clB = [](double x) { return x != 0.0; };
    const std::vector<std::string> cfgLines = settings::readAllLines(cfgPath);
    for (size_t li = 1; li < cfgLines.size(); ++li) {
        const std::string& line = cfgLines[li];
        if (sscanf(line.c_str(), "pinned %63s", key) == 1) {
            if (std::string(key) != "-") impl->pinnedCode = key;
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
        if (sscanf(line.c_str(), "%63s %lf", key, &v) != 2) continue;
        std::string k = key;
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
        else if (k == "sunVisible") impl->sunVisible = clB(v);   // M11
        else if (k == "sunProduct") impl->sunProduct = glm::clamp((int)v, 0, 1);   // M11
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
        else if (k == "tecCacheEnabled") impl->tecCacheEnabled = clB(v);   // M10
        else if (k == "tecCacheMaxAgeH") impl->tecCacheMaxAgeH = glm::clamp((double)v, 1.0, 168.0);   // M10
        // DW.17: se ignora tecDepthSlots de settings antiguos (siempre 432).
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
    }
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
        sdo.setVisible(impl->sunVisible);
        const SdoProduct want = impl->sunProduct == 1 ? SdoProduct::A304 : SdoProduct::HMIIF;
        const SdoProduct other = impl->sunProduct == 1 ? SdoProduct::HMIIF : SdoProduct::A304;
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
                    // solar wind/aurora/Kp — que comparten ESTE hilo. Salto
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
                    se.data = esa.getData().valid ? "disk cache" : "mock (offline)";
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
                // 300 s; stale <= 5 min, irrelevante para fulguraciones — sello).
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
//   0 = A pineada -> B hover (estaciones); 1 = A/B manual; 2 = punto fijo ±2°.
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
    if (!impl->tecCacheEnabled) return;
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
                                             impl->tecCacheEnabled);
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
// adaptado: GL_RGB8 — JPG sin alpha — LINEAR + CLAMP, sin mipmaps).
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
    if (!impl->sunVisible) return;
    SunPanelInput in;
    const int dp = impl->sunProduct >= 0 && impl->sunProduct <= 1 ? impl->sunProduct : 0;
    in.texId = impl->sunTex[dp];
    auto ix = impl->getIndices();
    in.spots = ix ? &ix->spots : nullptr;
    in.utc = (double)std::time(nullptr);
    in.pProduct = &impl->sunProduct;
    in.pKick = &impl->sdoKick;
    in.pVisible = &impl->sunVisible;
    const bool a304 = impl->sunProduct == 1;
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
    // misma cache/estampado que usa update() — lambda dentro del metodo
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

void App::render() {
    // --- Pass 1: Render scene to FBO ---
    impl->sceneFBO.bind();
    glClearColor(0.01f, 0.01f, 0.02f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glm::mat4 view = impl->camera.getViewMatrix();
    glm::mat4 proj = glm::perspective(
        glm::radians(impl->camera.fov),
        impl->camera.aspect,
        impl->camera.nearP,
        impl->camera.farP
    );

    // Stars (first, behind everything)
    if (impl->showStars) {
        glDepthMask(GL_FALSE);
        impl->starShader.use();
        impl->starShader.setMat4("u_view", view);
        impl->starShader.setMat4("u_projection", proj);
        impl->starShader.setFloat("u_time", impl->time);
        impl->stars.render();
        glDepthMask(GL_TRUE);
    }

    // Earth
    glm::mat4 model = glm::mat4(1.0f);
    // Posicion real de la camara (Camera::position no se actualiza al orbitar;
    // se extrae de la matriz de vista para el especular/fresnel).
    glm::vec3 camPos = glm::vec3(glm::inverse(view)[3]);
    if (impl->showEarth) {
        impl->earthShader.use();
        impl->earthShader.setMat4("u_model", model);
        impl->earthShader.setMat4("u_view", view);
        impl->earthShader.setMat4("u_projection", proj);
        impl->earthShader.setVec3("u_sunDir", impl->sunDirection);
        impl->earthShader.setVec3("u_cameraPos", camPos);
        impl->earthShader.setFloat("u_night", impl->nightLevel);
        impl->earthShader.setFloat("u_time", impl->time);
        impl->earthShader.setFloat("u_cloudAmt", impl->cloudAmt);
        impl->earthShader.setInt("u_texture", 0);
        impl->earthShader.setInt("u_nightTex", 1);
        // M6 (plan 9.3): 1 = aerial perspective + sombra de nubes en earth.frag.
        // 0 = camino pre-M6 exacto (aceptacion 6: Atmosphere OFF = 16b6fa5).
        impl->earthShader.setInt("u_atmoOn", impl->showAtmosphere ? 1 : 0);
        impl->earth.render();
    }

    // (Atmosfera y terminador: se dibujan en el pase aditivo post-bloom para
    // que el halo salga nitido y no se queme a blanco con el bloom.)

    // M9f (paridad demo): el ribbon HF se dibuja AQUI (pase de escena,
    // antes del resolve) para que alimente el bloom como el TubeGeometry
    // de la demo — en overlays post-bloom jamas lo hacia. Estado propio
    // (el bloque fija el suyo despues); depth test de escena intacto.
    if (impl->hfTraceVisible) {   // DW.16: ruta siempre visible (gris sin dato)
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        glDepthMask(GL_FALSE);
        impl->hfTrace.render(view, proj, camPos, impl->time);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
    }
    // Release-prep (paridad demo: en la demo florecen): las ionosondas se
    // dibujan AQUI (pase de escena, pre-bloom) en vez del overlay post-bloom.
    // Estado propio como el bloque M9f; IonosondeLayer no fija blend.
    {
        const bool showPtsScene = impl->ionosondeLayer.isVisible() &&
                                  impl->legendSolo == Impl::SoloTarget::None;
        if (showPtsScene) {
            glEnable(GL_DEPTH_TEST);
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE);
            glDepthMask(GL_FALSE);
            impl->ionosondeLayer.render(view, proj);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            glDepthMask(GL_TRUE);
            glDisable(GL_BLEND);
        }
    }
    impl->sceneFBO.unbind();
    // M1: resolve MSAA -> colorTexture ANTES del bloom (las pasadas 2 y 3
    // siguen leyendo colorTexture; no-op con samples == 0).
    impl->sceneFBO.resolve();

    // --- Pass 2: Bloom ---
    if (impl->bloomEnabled) {
        glDisable(GL_DEPTH_TEST);
        impl->bloomShader.use();

        // Horizontal pass
        impl->bloomFBO[0].bind();
        glClearColor(0, 0, 0, 1);
        glClear(GL_COLOR_BUFFER_BIT);
            impl->bloomShader.setVec2("u_direction", glm::vec2(1.0f, 0.0f));
        impl->bloomShader.setVec2("u_resolution", glm::vec2((float)impl->bloomFBO[0].width, (float)impl->bloomFBO[0].height));
        impl->bloomShader.setFloat("u_threshold", impl->bloomThreshold);
        impl->bloomShader.setFloat("u_intensity", impl->bloomIntensity);
        impl->bloomShader.setInt("u_pass", 0);   // M1: pasada H (sin intensity)
        impl->bloomShader.setInt("u_texture", 0);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, impl->sceneFBO.colorTexture);
        glBindVertexArray(impl->quadVAO);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        impl->bloomFBO[0].unbind();

        // Vertical pass
        impl->bloomFBO[1].bind();
        glClearColor(0, 0, 0, 1);
        glClear(GL_COLOR_BUFFER_BIT);
            impl->bloomShader.setVec2("u_direction", glm::vec2(0.0f, 1.0f));
        impl->bloomShader.setInt("u_pass", 1);   // M1: pasada V (aplica intensity)
        impl->bloomShader.setFloat("u_threshold", hfc::bloomBypassThreshold());  // M9f: V en passthrough (la H umbraliza; smoothstep(-1,-0.75,l>=0)=1)
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, impl->bloomFBO[0].colorTexture);
        glBindVertexArray(impl->quadVAO);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        impl->bloomFBO[1].unbind();

        // DW.27 V5b: cascada mip ADITIVA sobre el resultado V ya calculado.
        // Las dos pasadas gold (H/V con los 24 pesos) NO se tocan. Con el
        // flag OFF este bloque no corre: salida byte-identica al head.
        if (impl->bloomMipEnabled && impl->bloomDownShader.program != 0 &&
            impl->bloomUpShader.program != 0) {
            GLuint srcTex = impl->bloomFBO[1].colorTexture;
            int srcW = impl->bloomFBO[1].width, srcH = impl->bloomFBO[1].height;
            glDisable(GL_DEPTH_TEST);
            glBindVertexArray(impl->quadVAO);
            impl->bloomDownShader.use();
            impl->bloomDownShader.setInt("u_texture", 0);
            for (int i = 0; i < 3; ++i) {
                impl->bloomMipFBO[i].bind();
                glActiveTexture(GL_TEXTURE0);
                glBindTexture(GL_TEXTURE_2D, srcTex);
                impl->bloomDownShader.setVec2("u_texel",
                    glm::vec2(1.0f / (float)std::max(srcW, 1),
                              1.0f / (float)std::max(srcH, 1)));
                glDrawArrays(GL_TRIANGLES, 0, 6);
                srcTex = impl->bloomMipFBO[i].colorTexture;
                srcW = impl->bloomMipFBO[i].width;
                srcH = impl->bloomMipFBO[i].height;
            }
            glEnable(GL_BLEND);
            glBlendFunc(GL_ONE, GL_ONE);
            impl->bloomUpShader.use();
            impl->bloomUpShader.setInt("u_texture", 0);
            for (int i = 2; i >= 0; --i) {
                if (i == 2) impl->bloomFBO[1].bind();
                else        impl->bloomMipFBO[i - 1].bind();
                glActiveTexture(GL_TEXTURE0);
                glBindTexture(GL_TEXTURE_2D, impl->bloomMipFBO[i].colorTexture);
                impl->bloomUpShader.setVec2("u_texel",
                    glm::vec2(1.0f / (float)std::max(impl->bloomMipFBO[i].width, 1),
                              1.0f / (float)std::max(impl->bloomMipFBO[i].height, 1)));
                glDrawArrays(GL_TRIANGLES, 0, 6);
            }
            glDisable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            glBindVertexArray(0);
            impl->bloomFBO[1].unbind();
        }

        // Restaurar el viewport a resolución completa: unbind() no lo restaura y el
        // composite/ImGui se dibujarían a mitad de resolución (globo de otro tamaño + borroso).
        glViewport(0, 0, winW, winH);

        glEnable(GL_DEPTH_TEST);
    }

    // --- Overlays: se dibujan en sceneFBO DESPUES de computar el bloom (no
    // alimentan el bright-pass: sin realimentacion ni quemado) pero ANTES del
    // composite: el bloom ya calculado (solo Tierra) se les anade encima y el
    // tonemap ACES les afecta igual que al resto de la escena.
    bool additiveDrawn = false;
    // Hover-solo de leyenda (frame anterior): aislar una entrada ionosferica.
    // Fondo (Tierra/estrellas) y referencia (atmosfera/terminador/anillos)
    // siempre se dibujan; el resto solo si no hay solo o si es el elegido.
    Impl::SoloTarget solo = impl->legendSolo;
    auto soloOk = [&](Impl::SoloTarget t) {
        return solo == Impl::SoloTarget::None || solo == t;
    };
    bool showTec = impl->tecLayer.isVisible() && soloOk(Impl::SoloTarget::Main);
    bool showShell = impl->shellLayer.isVisible() && soloOk(Impl::SoloTarget::Main);
    bool showPeak = impl->peakShell.isVisible() && soloOk(Impl::SoloTarget::Peak);
    bool showModel = impl->tecColShell.isVisible() && soloOk(Impl::SoloTarget::Model);
    bool showVol = impl->volumeLayer.isVisible() && soloOk(Impl::SoloTarget::Volume);
    bool showVolScene = showVol && impl->volumeMode == 0;   // con tonemap
    bool showVolCat = showVol && impl->volumeMode == 1;     // post-composite, exacto
    // (showPts: pase de escena pre-bloom desde release-prep; solo sigue para el resto)
    bool showSW = impl->solarWindLayer.isVisible() && solo == Impl::SoloTarget::None;
    bool showFar = impl->faradayLayer.isVisible() && solo == Impl::SoloTarget::None;
    bool showAur = impl->auroraLayer.isVisible() && solo == Impl::SoloTarget::None;
    bool showSlice = impl->sliceOn && impl->sliceLayer.isVisible() && solo == Impl::SoloTarget::None;
    if (impl->showAtmosphere || impl->terminatorVisible || showTec || showSW || showFar || showAur || showShell || showVolScene || showPeak || showModel || showSlice || impl->refShells.isVisible() || impl->geospace.hasVisible() ||
        impl->magnetosphere.visible() || impl->swRiver.visible() || impl->vanAllen.visible() || impl->westFord.visible() ||
        impl->wsprArcs.visible() || impl->cme.visible() || impl->whistlers.visible()) {
        impl->sceneFBO.bind();
        glViewport(0, 0, winW, winH);
        glEnable(GL_DEPTH_TEST);
        glDepthMask(GL_FALSE);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        // Atmosfera primero (halo base bajo las capas de datos).
        if (impl->showAtmosphere) {
            // M6 (P3, plan 9.1): escala = ATM_R del shader. El literal 1.0255f va
            // CRUZADO con la constante ATM_R de shaders/atmosphere.frag y con el
            // bake de la LUT en Atmosphere.cpp — mantener los tres sincronizados.
            glm::mat4 atmoModel = glm::scale(glm::mat4(1.0f), glm::vec3(1.0255f));
            impl->atmosphereShader.use();
            impl->atmosphereShader.setMat4("u_model", atmoModel);
            impl->atmosphereShader.setMat4("u_view", view);
            impl->atmosphereShader.setMat4("u_projection", proj);
            impl->atmosphereShader.setVec3("u_sunDir", impl->sunDirection);
            impl->atmosphereShader.setVec3("u_cameraPos", camPos);
            // M6 (plan 9.4): calidad 0 = High / 1 = LUT + intensidad (slider P5).
            impl->atmosphereShader.setInt("u_lutMode",
                                          impl->physicalSkyEnabled ? 2 : impl->atmoQuality);
            impl->atmosphereShader.setFloat("u_intensity", impl->atmoIntensity);
            impl->atmosphereShader.setInt("u_lutTex", 0);
            // M6: aditivo PURO para la atmosfera. El frag escribe alpha = luminancia
            // (plan 9.1); con (SRC_ALPHA, ONE) la contribucion seria col*alpha
            // (cuadratica) y el limbo azul (col ~ 0.02-0.12) quedaria en negro.
            // Se restaura el blend del bloque justo despues del draw.
            glBlendFunc(GL_ONE, GL_ONE);
            impl->atmosphere.render();   // M6 (P2): cull + LUT bind dentro
            glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        }
        if (showTec) impl->tecLayer.render(view, proj);
        if (showShell) impl->shellLayer.render(view, proj);
        if (showPeak) impl->peakShell.render(view, proj);
        if (showModel) impl->tecColShell.render(view, proj);
        if (showVolScene) {
            // S-2: sol del frame para la sombra dura del volumen.
            impl->volumeLayer.setSunDirection(impl->sunDirection);
            impl->volumeLayer.render(view, proj, camPos);
        }
        if (showSlice) impl->sliceLayer.render(view, proj);
        // Terminador aqui (post-bloom): linea fina y nitida, sin quemarse.
        if (impl->terminatorVisible) {
            impl->terminatorShader.use();
            glm::mat4 tmodel = glm::mat4(1.0f);
            impl->terminatorShader.setMat4("u_model", tmodel);
            impl->terminatorShader.setMat4("u_view", view);
            impl->terminatorShader.setMat4("u_projection", proj);
            impl->terminator.render();
        }
        if (impl->refShells.isVisible()) impl->refShells.render(view, proj);
        // Port web: grey line (bajo las capas de datos) + anillo Dst + electrojets.
        if (impl->geospace.hasVisible()) impl->geospace.render(view, proj);
        // Lote 2: magnetosfera (escala real), cinturones y anillo West Ford.
        if (impl->magnetosphere.visible()) impl->magnetosphere.render(view, proj);
        // Lote 5E: rio de viento solar (particulas). Tamano de punto atenuado
        // por distancia: H / (2*tan(fov/2)) con H en pixeles del framebuffer.
        if (impl->swRiver.visible()) {
            const float pixelScale = 0.5f * (float)winH /
                std::tan(glm::radians(impl->camera.fov) * 0.5f);
            impl->swRiver.render(view, proj, pixelScale);
        }
        if (impl->vanAllen.visible()) impl->vanAllen.render(view, proj);
        if (impl->westFord.visible()) impl->westFord.render(view, proj);
        // Lote 3: datos externos (arcos WSPR, frente CME, whistlers).
        if (impl->wsprArcs.visible()) impl->wsprArcs.render(view, proj);
        if (impl->cme.visible()) impl->cme.render(view, proj);
        if (impl->whistlers.visible()) impl->whistlers.render(view, proj);
        // Lote 4A: satelites (puntos por regimen + anillos instantaneos).
        if (impl->satLayer.visible()) impl->satLayer.render(view, proj);
        // (showPts: pase de escena pre-bloom desde release-prep)
        if (showSW) impl->solarWindLayer.render(view, proj);
        if (showFar) impl->faradayLayer.render(view, proj);
        if (showAur) impl->auroraLayer.render(view, proj);
        if (impl->auroraCurtains.visible()) impl->auroraCurtains.render(view, proj);
        // DW.29 V10a: fuente unica del flare = XrayAdapter::flareFactor.
        float dFlare = 0.0f;
        if (impl->lastXray && impl->lastXray->latest.valid)
            dFlare = XrayAdapter::flareFactor(impl->lastXray->latest.flux);
        impl->lowerLayers.setDLayerParams(impl->sunDirection, dFlare);
        if (impl->dLayerEnabled) impl->lowerLayers.renderD(view, proj);
        if (impl->es3dEnabled) impl->lowerLayers.renderEs(view, proj);
        // DW.30 V10b: mismo binario, cero draws nuevos con todo OFF.
        float midTec = 0.0f;
        const GridData& midGrid = impl->tecLayer.getGrid();
        if (midGrid.valid && !midGrid.values.empty())
            midTec = glm::clamp(*std::max_element(midGrid.values.begin(),
                                                 midGrid.values.end()) / 40.0f, 0.0f, 1.0f);
        impl->midLayers.setParams(currentKp(), midTec, impl->sunDirection,
                                  v10bDipoleAxis(), (float)impl->time);
        if (impl->plasmaEnabled) impl->midLayers.renderPlasmasphere(view, proj);
        if (impl->anomalyEnabled) impl->midLayers.renderAnomaly(view, proj);
        if (impl->toiEnabled) impl->midLayers.renderToi(view, proj);
        // DW.33 V11a: un draw con flag ON, cero con OFF.
        if (impl->heliosphereView) {
            impl->helio.setSunDirection(impl->sunDirection);
            impl->helio.render(view, proj);
        }
        if (impl->probeMarkersEnabled) {
            impl->helioProbes.setProbeStates(impl->voyagerSnap.v1.fix.valid,
                                             impl->voyagerSnap.v2.fix.valid);
            impl->helioProbes.renderProbes(view, proj);
        }
        if (impl->moonCrossingEnabled) {
            impl->helioProbes.setMoonTime((float)impl->time);
            impl->helioProbes.renderMoon(view, proj);
        }
        // M8 (plan 11.3): el ribbon se dibuja en el pase de escena (M9f,
        // antes del resolve) para alimentar el bloom; aqui ya no va nada.
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
        impl->sceneFBO.unbind();
        // M1: re-resolver tras los overlays (el composite lee colorTexture;
        // mismo blit que antes del bloom, no-op sin MSAA).
        impl->sceneFBO.resolve();
        glViewport(0, 0, winW, winH);
        additiveDrawn = true;
    }

    // --- Pass 3: Composite to screen (o a compFBO con god rays) ---
    // M'-2: puerta CPU del god rays (costo 0 si no aplica): sol en pantalla
    // y delante del limbo. Sin god rays el camino es byte a byte el de hoy.
    const glm::mat4 godVP = proj * view;
    const glm::vec3 godSun = glm::normalize(impl->sunDirection);
    const godrays::SunProj gsp = godrays::projectSun(godVP, camPos, godSun);
    const bool gLimbo = godrays::rayHitsEarth(camPos, godSun);
    const bool doGodrays = impl->godraysEnabled && impl->compFBO.colorTexture != 0 &&
                           !impl->temporalAccum &&   // DW.22: incompatibles, flag OFF intacto
                           !godrays::gateSkip(gsp, gLimbo);
    if (doGodrays || impl->temporalAccum)
        impl->compFBO.bind();
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glDisable(GL_DEPTH_TEST);
    impl->compositeShader.use();

    // Unit 0 = scene
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, impl->sceneFBO.colorTexture);
    impl->compositeShader.setInt("u_scene", 0);

    // Unit 1 = bloom (DO NOT rebind GL_TEXTURE0!)
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, impl->bloomFBO[1].colorTexture);
    impl->compositeShader.setInt("u_bloom", 1);

    impl->compositeShader.setBool("u_bloomEnabled", impl->bloomEnabled);
    impl->compositeShader.setFloat("u_bloomStrength", impl->bloomStrength);
    impl->compositeShader.setBool("u_toneMap", impl->toneMap);
    impl->compositeShader.setFloat("u_exposure", impl->exposure);
    // DW.25 V5a: efectos en LDR, tras el pow sRGB local del shader.
    impl->compositeShader.setBool("u_grade", impl->cinematicGrade);
    impl->compositeShader.setFloat("u_grain", impl->gradeGrain);
    impl->compositeShader.setFloat("u_vignette", impl->gradeVignette);
    impl->compositeShader.setFloat("u_ca", impl->gradeCA);
    impl->compositeShader.setFloat("u_time", impl->time);
    impl->compositeShader.setVec2("u_resolution",
                                  glm::vec2((float)winW, (float)winH));
    // DW.27 V5b: unidad 2 = LUT 3D (siempre enlazada; inactiva con flag OFF).
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_3D, impl->lut3dTexture);
    impl->compositeShader.setInt("u_lut3d", 2);
    impl->compositeShader.setBool("u_lutEnabled", impl->lut3dEnabled);
    // V6 solo en tour/cine (cineMode), nunca en la vista interactiva.
    impl->compositeShader.setBool("u_dofEnabled", impl->dofEnabled && impl->cineMode);
    impl->compositeShader.setFloat("u_dofStrength", impl->dofStrength);
    glActiveTexture(GL_TEXTURE0);

    // Draw fullscreen quad with persistent VAO
    glBindVertexArray(impl->quadVAO);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);

    // M'-2: pase god rays fullscreen a pantalla (post-ACES, aditivo sobre la
    // color resuelta). Solo si la puerta CPU lo aprobo.
    if (doGodrays) {
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glViewport(0, 0, winW, winH);
        glDisable(GL_DEPTH_TEST);
        impl->godraysShader.use();
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, impl->compFBO.colorTexture);
        impl->godraysShader.setInt("u_scene", 0);
        impl->godraysShader.setVec2(
            "u_sunUV", glm::vec2(gsp.x * 0.5f + 0.5f, gsp.y * 0.5f + 0.5f));
        impl->godraysShader.setVec3("u_sunColor",
                                    glm::vec3(godrays::SUN_R, godrays::SUN_G, godrays::SUN_B));
        impl->godraysShader.setFloat("u_gain", godrays::GAIN);
        impl->godraysShader.setFloat("u_decay", godrays::DECAY);
        impl->godraysShader.setFloat("u_radius", godrays::MAX_RADIUS);
        impl->godraysShader.setFloat("u_falloffK", godrays::FALLOFF_K);
        impl->godraysShader.setFloat("u_aspect",
                                     (winH > 0) ? (float)winW / (float)winH : 1.0f);
        const glm::mat4 godInv = glm::inverse(godVP);
        impl->godraysShader.setMat4("u_invViewProj", godInv);
        impl->godraysShader.setVec3("u_camPos", camPos);
        glBindVertexArray(impl->quadVAO);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        glBindVertexArray(0);
    }

    // DW.22: acumulacion temporal. Sin reproyeccion por depth: la historia
    // se DESCARTA al girar la camara (reset en update), asi el ghosting no
    // puede confundirse con la edad del dato. clamp vecinal en el shader.
    if (impl->temporalAccum && impl->histFBO[0].colorTexture &&
        impl->histFBO[1].colorTexture) {
        const int next = 1 - impl->temporalCur;
        impl->histFBO[next].bind();
        if (impl->temporalClear) {
            glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT);
        }
        impl->temporalShader.use();
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, impl->compFBO.colorTexture);
        impl->temporalShader.setInt("u_current", 0);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, impl->histFBO[impl->temporalCur].colorTexture);
        impl->temporalShader.setInt("u_history", 1);
        impl->temporalShader.setFloat("u_alpha", 0.90f);
        impl->temporalShader.setVec2("u_texel",
            glm::vec2(1.0f / (float)std::max(impl->compFBO.width, 1),
                      1.0f / (float)std::max(impl->compFBO.height, 1)));
        glBindVertexArray(impl->quadVAO);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        glBindVertexArray(0);

        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glViewport(0, 0, winW, winH);
        impl->temporalShader.use();
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, impl->histFBO[next].colorTexture);
        impl->temporalShader.setInt("u_current", 0);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, impl->histFBO[next].colorTexture);
        impl->temporalShader.setInt("u_history", 1);
        impl->temporalShader.setFloat("u_alpha", 1.0f);
        glBindVertexArray(impl->quadVAO);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        glBindVertexArray(0);
        impl->temporalCur = next;
        impl->temporalClear = false;
    }

    glActiveTexture(GL_TEXTURE0);
    glEnable(GL_DEPTH_TEST);

    // --- Pass 3b: capa categorica DESPUES del composite (colores exactos,
    // sin tonemap ni bloom; oclusion terrestre analitica en el shader).
    if (showVolCat) {
        glDepthMask(GL_FALSE);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        // S-2: mismo sol del frame que en el pase de escena.
        impl->volumeLayer.setSunDirection(impl->sunDirection);
        impl->volumeLayer.render(view, proj, camPos);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
    }
    // UI-117B: Limb en modo Chapman — muestrea sceneFBO (sin categorico);
    // con Chapman se hace blit GPU->GPU del rect ya compuesto (post-3b).
    // Gate estricto: coste solo con Limb abierto Y Chapman activo.
    // Rect 1:1 con el bloque de la ventana (uvc bottom-up, flip en UV).
    impl->limbCatReady = false;
    if (showVolCat && impl->pipVisible && impl->showWinLimb) {
        if (!impl->limbFBO.fbo && !impl->limbFBO.init(320, 190))
            fprintf(stderr, "[App] limbFBO init failed\n");
        else {
            glm::vec3 vdL = glm::normalize(-camPos);
            glm::vec3 rrL = glm::cross(vdL, glm::vec3(0.0f, 1.0f, 0.0f));
            glm::vec2 uvcL(-1.0f, -1.0f);
            if (glm::length(rrL) > 1e-4f) {
                glm::vec3 limbL = glm::normalize(rrL);
                glm::vec4 cL = proj * view * glm::vec4(limbL, 1.0f);
                if (cL.w > 0.0f) {
                    glm::vec3 ndcL = glm::vec3(cL) / cL.w;
                    if (ndcL.x > -1.0f && ndcL.x < 1.0f && ndcL.y > -1.0f && ndcL.y < 1.0f)
                        uvcL = glm::vec2(ndcL.x * 0.5f + 0.5f, ndcL.y * 0.5f + 0.5f);
                }
            }
            if (uvcL.x >= 0.0f) {
                float hwL = 0.055f;
                float hhL = hwL * (320.0f / 190.0f) / ((float)winW / (float)winH);
                float x0L = glm::clamp(uvcL.x - hwL, 0.0f, 1.0f);
                float x1L = glm::clamp(uvcL.x + hwL, 0.0f, 1.0f);
                float y0L = glm::clamp(uvcL.y - hhL, 0.0f, 1.0f);
                float y1L = glm::clamp(uvcL.y + hhL, 0.0f, 1.0f);
                glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
                glBindFramebuffer(GL_DRAW_FRAMEBUFFER, impl->limbFBO.fbo);
                glBlitFramebuffer((int)(x0L * winW), (int)(y0L * winH), (int)(x1L * winW), (int)(y1L * winH),
                                  0, 0, 320, 190, GL_COLOR_BUFFER_BIT, GL_LINEAR);
                glBindFramebuffer(GL_FRAMEBUFFER, 0);
                impl->limbCatReady = true;
            }
        }
    }

    // --- ImGui --- (Hide UI lo oculta todo salvo el aviso breve;
    // siempre visible mientras llegan los datos iniciales)
    bool loading = !impl->initialLoadDone.load();
    bool uiHidden = impl->hideUI && (float)glfwGetTime() >= impl->cineHintUntil && !loading;
    if (!uiHidden) {
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();

    // UI-091: barra de menus (particion 090) — System/Globe/Ionosphere/Space/Radio + Windows.
    if (ImGui::BeginMainMenuBar()) {
        // Lote 3: el estado se recalcula cada frame; solo la rama que dibuja
        // "Provider status" lo pone a true. Asi cerrar el menu detiene los
        // fetch de las fuentes con capa (no quedan descargas huerfanas).
        impl->provStatusOpen = false;
        if (ImGui::BeginMenu("System")) {
    ImGui::Text("FPS: %.1f", ImGui::GetIO().Framerate);
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Frames per second. Below ~30 the view feels sluggish (try disabling Bloom).");
    ImGui::Text("OpenGL: %s", glGetString(GL_VERSION));
    ImGui::Checkbox("Bloom", &impl->bloomEnabled);
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Post-process glow on Earth/atmosphere. Ionosphere layers are drawn afterwards, so they never bloom.");
    if (ImGui::SliderFloat("Threshold", &impl->bloomThreshold, 0.0f, 1.0f)) {
        impl->bloomThreshold = glm::clamp(impl->bloomThreshold, 0.0f, 1.0f);
    }
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Bright-pass threshold: only pixels brighter than this feed the glow. Lower = stronger, more diffuse glow. Soft knee (0.6 wide): the glow fades in smoothly instead of popping.");
    if (ImGui::SliderFloat("Intensity", &impl->bloomIntensity, 0.0f, 3.0f)) {
        impl->bloomIntensity = glm::clamp(impl->bloomIntensity, 0.0f, 3.0f);
    }
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Blur pass gain, LINEAR since M1 (it used to behave as its square). Scales the extracted bright areas before compositing; old settings are migrated once on load.");
    if (ImGui::SliderFloat("Strength", &impl->bloomStrength, 0.0f, 2.0f)) {
        impl->bloomStrength = glm::clamp(impl->bloomStrength, 0.0f, 2.0f);
    }
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Final mix: how much glow is added over the scene. 0 = no visible effect even if Bloom is on.");
    ImGui::Checkbox("Tone map", &impl->toneMap);
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("ACES tone mapping on scene+bloom: highlights roll off instead of clipping to flat white. Off = original image, for A/B comparison.");
    if (ImGui::SliderFloat("Exposure", &impl->exposure, 0.2f, 2.5f)) {
        impl->exposure = glm::clamp(impl->exposure, 0.2f, 2.5f);
    }
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Manual exposure for the tone mapping curve. Only applies when Tone map is on.");
    ImGui::Checkbox("Cinematic grade", &impl->cinematicGrade);
    if (ImGui::IsItemHovered())
        ImGui::SetItemTooltip("DW.25 V5a: off by default = original composite output. On = film grain, vignette and per-channel chromatic aberration applied in LDR AFTER the local sRGB encode, never before. No new FBO and no GL_FRAMEBUFFER_SRGB.");
    if (impl->cinematicGrade) {
        ImGui::SliderFloat("Grain", &impl->gradeGrain, 0.0f, 0.15f);
        ImGui::SliderFloat("Vignette", &impl->gradeVignette, 0.0f, 1.0f);
        ImGui::SliderFloat("Chromatic ab.", &impl->gradeCA, 0.0f, 0.02f);
        impl->gradeGrain = glm::clamp(impl->gradeGrain, 0.0f, 0.15f);
        impl->gradeVignette = glm::clamp(impl->gradeVignette, 0.0f, 1.0f);
        impl->gradeCA = glm::clamp(impl->gradeCA, 0.0f, 0.02f);
    }
    ImGui::Checkbox("Tour DOF (approx.)", &impl->dofEnabled);
    if (ImGui::IsItemHovered())
        ImGui::SetItemTooltip("DW.43 V6: off by default. Only active in tour/cinema mode. Approximate radial blur (4 taps), NOT true depth-of-field: the project has no depth texture and DW.22 discards history on camera motion.");
    if (impl->dofEnabled)
        ImGui::SliderFloat("DOF strength", &impl->dofStrength, 0.0f, 12.0f);
    ImGui::Checkbox("3D LUT", &impl->lut3dEnabled);
    if (ImGui::IsItemHovered())
        ImGui::SetItemTooltip("DW.27 V5b: off by default. On = procedural 32^3 RGBA16F LUT applied at the very end of the composite, in LDR. Identity at defaults (contrast 1, saturation 1, lift 0); no external asset.");
    if (impl->lut3dEnabled) {
        bool changed = false;
        changed |= ImGui::SliderFloat("LUT contrast", &impl->lutContrast, 0.5f, 2.0f);
        changed |= ImGui::SliderFloat("LUT saturation", &impl->lutSaturation, 0.0f, 2.0f);
        changed |= ImGui::SliderFloat("LUT lift", &impl->lutLift, 0.0f, 0.25f);
        if (changed) {
            impl->lutContrast = glm::clamp(impl->lutContrast, 0.5f, 2.0f);
            impl->lutSaturation = glm::clamp(impl->lutSaturation, 0.0f, 2.0f);
            impl->lutLift = glm::clamp(impl->lutLift, 0.0f, 0.25f);
            buildLut3dTexture(impl->lut3dTexture, impl->lutContrast,
                              impl->lutSaturation, impl->lutLift);
        }
    }
    ImGui::Checkbox("Bloom mip cascade", &impl->bloomMipEnabled);
    if (ImGui::IsItemHovered())
        ImGui::SetItemTooltip("DW.27 V5b: off by default. On = three extra mip levels (1/4, 1/8, 1/16) downsample + additive upsample over the existing bloom. The pinned M1/M9f/M9g gold passes are untouched.");
    {
        // M1: MSAA de escena 0/2/4 (persistible). El cambio recrea los targets
        // en caliente: mismo punto de recreacion que el resize (hilo seguro).
        const char* msaaNames[3] = { "Off", "2x", "4x" };
        int msaaIdx = (impl->msaaSamples >= 4) ? 2 : (impl->msaaSamples == 2 ? 1 : 0);
        if (ImGui::SliderInt("MSAA", &msaaIdx, 0, 2, msaaNames[msaaIdx])) {
            impl->msaaSamples = msaaIdx * 2;   // 0 / 2 / 4
            recreateRenderTargets(winW, winH);
        }
        if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Multisample anti-aliasing on the 3D scene (shells, terminator, station points). Rebuilds render targets on change; 0 = off (fastest, for weak GPUs and A/B).");
    }
    ImGui::Checkbox("God rays", &impl->godraysEnabled);
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Sun shafts screen-space (12 taps toward the projected sun, Earth-masked). Skipped at zero cost when the sun is off-screen or behind the planet.");
    if (ImGui::Checkbox("Cinema (C)", &impl->cineMode)) {
        snprintf(impl->hintMsg, sizeof(impl->hintMsg), "CINEMA %s - press C to exit",
                 impl->cineMode ? "ON" : "OFF");
        impl->cineHintUntil = (float)glfwGetTime() + 4.0f;
    }
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Cinema mode: slow auto-rotation. UI stays visible (use Hide UI to clear the screen).");
    if (ImGui::SliderFloat("Cine speed", &impl->cineSpeed, 0.005f, 0.30f, "%.3f rad/s")) {
        impl->cineSpeed = glm::clamp(impl->cineSpeed, 0.005f, 0.30f);
    }
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Auto-rotation speed in cinema mode (radians per second). 0.05 = one turn every ~2 min.");
    if (ImGui::Checkbox("Hide UI (H)", &impl->hideUI)) {
        if (impl->hideUI) {
            snprintf(impl->hintMsg, sizeof(impl->hintMsg), "UI HIDDEN - press H to restore");
            impl->cineHintUntil = (float)glfwGetTime() + 4.0f;
        }
    }
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Hide every panel and window. The hint fades after 4 s; press H to bring the UI back.");
    if (ImGui::Checkbox("Guided tour (T)", &impl->tourOn)) {
        if (impl->tourOn) {
            impl->tourT = 0.0f;
            snprintf(impl->hintMsg, sizeof(impl->hintMsg), "TOUR ON - press T or click to exit");
            impl->cineHintUntil = (float)glfwGetTime() + 4.0f;
        }
    }
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Guided camera tour (44 s): terminator, equatorial anomaly, aurora, storm. Any click aborts and hands the camera back where it is.");
    ImGui::Checkbox("Tour en espanol", &impl->tourSpanish);
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Tour overlay language: checked = Espanol, unchecked = English.");
    // FASE B (P5): bloque unico de atribucion (G7). Texto completo aqui;
    // los badges por fuente siguen visibles en sus paneles.
    if (ImGui::CollapsingHeader("Data sources & attribution")) {
        ImGui::TextWrapped("GIRO / LGDC community ionosonde data (CC BY-NC-SA 4.0, non-commercial educational use). Please cite: Reinisch, B. W., and I. A. Galkin, Global ionospheric radio observatory (GIRO), Earth, Planets and Space, 63, 377-381, doi:10.5047/eps.2011.03.001, 2011. SPASE: http://spase.info/SMWG/Observatory/GIRO.");
        ImGui::TextWrapped("Failover: prop.kc2g.com redistribution (GIRO data with permission, WWROF-supported, plus eSWua/INGV and NOAA feeds). Also: eSWua/INGV, DIAS, NOAA SWPC (GloTEC, SDO/HMI, sunspots).");
        ImGui::TextWrapped("Access policy: polite cadence and mirrors lower the risk; they don't remove it - we have measured 429/504 under load, which is why the kc2g failover exists.");
        ImGui::TextWrapped("IRTAM/GAMBIT (UML): retrospective IRTAM coefficients via LGDC gambit-coeffs (same GIRO citation above; 1 req/15 s per client, last 3 days unavailable by design).");
    }
    // M-prov-matrix (048): seccion viva dentro de Data sources (thin glue).
    if (ImGui::CollapsingHeader("Provider status (live)")) {
        impl->provStatusOpen = true;   // mantiene vivas las fuentes con fetch propio
        static double lastProvGate = -1.0;
        const double nowUtcPS = (double)std::time(nullptr);
        if (lastProvGate < 0.0 || nowUtcPS - lastProvGate >= 1.0) {
            lastProvGate = nowUtcPS;
            // 4 filas main-thread (accessors ya thread-safe) + copia.
            GiroAdapter::GiroNetStatus gs = impl->giro.getNetStatus();
            const int mode = impl->ionSourceMode.load();
            provstatus::Snapshot s0;
            s0.id = provstatus::PROV_GIRO;
            s0.hasData = gs.withData > 0;
            double latestT = 0.0;
            for (const auto& sm : impl->giro.getSamples())
                if (sm.valid && sm.timeUtc > latestT) latestT = sm.timeUtc;
            s0.dataEpoch = latestT;
            s0.fetching = impl->giro.isFetching();
            s0.rateLimited = (mode == Impl::SRC_KC2G_FALLBACK) ||
                             provstatus::hard429(gs.roundAttempts, gs.roundOk);
            s0.retryInMin = gs.retryInMin;
            if (gs.polled > 0)
                s0.data = std::to_string(gs.withData) + "/" +
                          std::to_string(gs.polled) + " st";
            if (gs.histHours > 0.0) {
                const int th = (int)(gs.histHours * 10.0);
                char hb[32];
                std::snprintf(hb, sizeof(hb), "%d.%d h", th / 10, th % 10);
                s0.data += " · hist ";
                s0.data += hb;
            }
            s0.error = gs.degraded > 0 ? ("backoff " + std::to_string(gs.degraded) + " st") : "";
            Kc2gAdapter::Kc2gStatus ks = impl->kc2g.getStatus();
            provstatus::Snapshot s1;
            s1.id = provstatus::PROV_KC2G;
            s1.hasData = ks.rows > 0;
            s1.dataEpoch = ks.lastOkUtc;
            s1.fetching = impl->kc2g.isFetching();
            // Sin filas no hay dato que anunciar: "0 rows" con la fila en off
            // se leia como si hubiera una descarga vacia (fuente nunca usada).
            if (s1.hasData) s1.data = std::to_string(ks.rows) + " rows";
            s1.error = impl->kc2g.getErrorMessage();
            const int nDias = impl->dias.getStationCount();
            provstatus::Snapshot s2;
            s2.id = provstatus::PROV_DIAS;
            s2.hasData = nDias > 0;
            s2.dataEpoch = impl->dias.getLastFetchTime();   // ultimo pase correcto
            s2.fetching = impl->dias.isFetching();
            if (s2.hasData) s2.data = std::to_string(nDias) + " st";
            s2.error = impl->dias.getErrorMessage();
            const EbroSample ebLatest = impl->ebro.getLatest();
            provstatus::Snapshot s3;
            s3.id = provstatus::PROV_EBRO;
            s3.hasData = ebLatest.valid;
            s3.dataEpoch = ebLatest.timeUtc;
            s3.fetching = impl->ebro.isFetching();
            if (ebLatest.valid && std::isfinite(ebLatest.foF2)) {
                char eb[32];
                std::snprintf(eb, sizeof(eb), "foF2 %.1f", (double)ebLatest.foF2);
                s3.data = eb;
            }
            s3.error = impl->ebro.getErrorMessage();

            // Lote 3: las tres fuentes con fetch propio. dataEpoch es el
            // instante del ultimo fetch CORRECTO (no la fecha del evento
            // ENLIL, que puede ser de dias atras): mide frescura de la fuente,
            // no edad del dato modelado. Mientras su capa y el panel Geospace
            // esten apagados no hay fetch: la fila queda "off", su estado real.
            provstatus::Snapshot s4;
            s4.id = provstatus::PROV_WSPR;
            s4.hasData = impl->wsprSnap.valid;
            s4.dataEpoch = impl->wsprSnap.valid ? impl->wsprSnap.timeUtc : 0.0;
            s4.fetching = impl->wsprAdapter.isFetching();
            if (s4.hasData)
                s4.data = std::to_string((int)impl->wsprSnap.spots.size()) + " spots";
            s4.error = impl->wsprAdapter.getErrorMessage();

            provstatus::Snapshot s5;
            s5.id = provstatus::PROV_ENLIL;
            s5.hasData = impl->cmeSnap.valid;
            s5.dataEpoch = impl->cmeSnap.valid ? impl->cmeSnap.timeUtc : 0.0;
            s5.fetching = impl->cmeAdapter.isFetching();
            if (s5.hasData) {
                // cmeCountdown ya empieza por "arrived ..."/"in ...": el "ETA"
                // delante solo alargaba la celda hasta recortarla.
                s5.data = impl->cmeSnap.hasEvent
                              ? CmeAdapter::cmeCountdown(
                                    impl->cmeSnap.event.arrivalUtc, nowUtcPS)
                              : std::string("sin ETA");
                char nb[40];
                std::snprintf(nb, sizeof(nb), " - %d sims",
                              impl->cmeSnap.event.simCount);
                s5.data += nb;
            }
            s5.error = impl->cmeAdapter.getErrorMessage();

            provstatus::Snapshot s6;
            s6.id = provstatus::PROV_NWS;
            s6.hasData = impl->stormSnap.valid;
            s6.dataEpoch = impl->stormSnap.valid ? impl->stormSnap.timeUtc : 0.0;
            s6.fetching = impl->stormAdapter.isFetching();
            if (s6.hasData)
                s6.data = std::to_string((int)impl->stormSnap.cells.size()) + " cells";
            s6.error = impl->stormAdapter.getErrorMessage();

            // Lote 4: fulguraciones DONKI y las dos imagenes solares. Las
            // imagenes no dibujan si no hay dato valido; su sello es el del
            // ultimo fetch correcto (o del cache servido, declarado).
            provstatus::Snapshot s7;
            s7.id = provstatus::PROV_FLR;
            s7.hasData = impl->flareSnap.valid;
            s7.dataEpoch = impl->flareSnap.valid ? impl->flareSnap.timeUtc : 0.0;
            s7.fetching = impl->flareAdapter.isFetching();
            if (s7.hasData) {
                s7.data = std::to_string((int)impl->flareSnap.events.size()) +
                          " flares";
                if (impl->flareSnap.fromCache) s7.data += " (cache)";
            }
            s7.error = impl->flareAdapter.getErrorMessage();

            const SolImage lascoImg =
                impl->solImages.getImage(SolProduct::LascoC2);
            provstatus::Snapshot s8;
            s8.id = provstatus::PROV_LASCO;
            s8.hasData = lascoImg.valid && impl->solUsed;
            s8.dataEpoch = lascoImg.valid ? lascoImg.timeUtc : 0.0;
            s8.fetching = impl->solImages.isFetching();
            if (s8.hasData) {
                char ib[40];
                std::snprintf(ib, sizeof(ib), "%dx%d", lascoImg.w, lascoImg.h);
                s8.data = ib;
                if (lascoImg.fromCache) s8.data += " (cache)";
            }
            s8.error = impl->solImages.getErrorMessage(SolProduct::LascoC2);

            const SolImage drapImg =
                impl->solImages.getImage(SolProduct::DrapGlobal);
            provstatus::Snapshot s9;
            s9.id = provstatus::PROV_DRAP;
            s9.hasData = drapImg.valid && impl->solUsed;
            s9.dataEpoch = drapImg.valid ? drapImg.timeUtc : 0.0;
            s9.fetching = impl->solImages.isFetching();
            if (s9.hasData) {
                char ib[40];
                std::snprintf(ib, sizeof(ib), "%dx%d", drapImg.w, drapImg.h);
                s9.data = ib;
                if (drapImg.fromCache) s9.data += " (cache)";
            }
            s9.error = impl->solImages.getErrorMessage(SolProduct::DrapGlobal);

            provstatus::Snapshot s10;
            s10.id = provstatus::PROV_TLE;
            s10.hasData = impl->satSnap.valid;
            s10.dataEpoch = impl->satSnap.valid ? impl->satSnap.timeUtc : 0.0;
            s10.fetching = impl->satAdapter.isFetching();
            if (s10.hasData) {
                s10.data = std::to_string((int)impl->satSnap.sats.size()) + " sats";
                if (impl->satSnap.source == TleSource::Cache ||
                    impl->satSnap.source == TleSource::SatNogsCache) {
                    s10.data += " (cache)";
                }
            }
            s10.error = impl->satAdapter.getErrorMessage();

            // Lote 5B: Voyager (JPL Horizons). dataEpoch = instante del ultimo
            // fetch correcto (el rango de la fila es de 00:00 UTC del dia).
            provstatus::Snapshot s11;
            s11.id = provstatus::PROV_VOYAGER;
            s11.hasData = impl->voyagerSnap.valid;
            s11.dataEpoch = impl->voyagerSnap.valid ? impl->voyagerSnap.timeUtc : 0.0;
            s11.fetching = impl->voyagerAdapter.isFetching();
            if (s11.hasData) {
                char v1b[32];
                v1b[0] = '\0';
                if (impl->voyagerSnap.v1.fix.valid)
                    std::snprintf(v1b, sizeof(v1b), "V1 %.1f AU",
                                  impl->voyagerSnap.v1.fix.au);
                char v2b[32];
                v2b[0] = '\0';
                if (impl->voyagerSnap.v2.fix.valid)
                    std::snprintf(v2b, sizeof(v2b), "V2 %.1f AU",
                                  impl->voyagerSnap.v2.fix.au);
                s11.data = v1b;
                if (v2b[0] != '\0') {
                    if (!s11.data.empty()) s11.data += " ";
                    s11.data += v2b;
                }
                if (impl->voyagerSnap.fromCache) s11.data += " (cache)";
            }
            s11.error = impl->voyagerAdapter.getErrorMessage();

            // Lote 5C: catalogo RBE (DONKI). dataEpoch = instante del ultimo
            // fetch correcto: los eventos de la ventana de 58 d pueden ser
            // viejos por diseno y no miden frescura de la fuente.
            provstatus::Snapshot s12;
            s12.id = provstatus::PROV_RBE;
            s12.hasData = impl->rbeSnap.valid;
            s12.dataEpoch = impl->rbeSnap.valid ? impl->rbeSnap.timeUtc : 0.0;
            s12.fetching = impl->rbeAdapter.isFetching();
            if (s12.hasData) {
                s12.data = std::to_string((int)impl->rbeSnap.events.size()) +
                           " events";
                if (impl->rbeSnap.fromCache) s12.data += " (cache)";
            }
            s12.error = impl->rbeAdapter.getErrorMessage();

            // Lote 5A: AE real de Kyoto. dataEpoch = instante del ultimo FETCH
            // correcto (la muestra publicada va con dias de retraso por diseno);
            // la celda Data si declara el dia del fichero servido.
            provstatus::Snapshot s13;
            s13.id = provstatus::PROV_AE;
            s13.hasData = impl->aeSnap.valid;
            s13.dataEpoch = impl->aeAdapter.getLastFetchTime();
            s13.fetching = impl->aeAdapter.isFetching();
            if (s13.hasData) {
                s13.data = std::to_string((int)impl->aeSnap.samples.size()) +
                           " min";
                if (!impl->aeSnap.sourceDay.empty())
                    s13.data += " " + impl->aeSnap.sourceDay;
                if (impl->aeSnap.fromCache) s13.data += " (cache)";
            }
            s13.error = impl->aeAdapter.getErrorMessage();
            {
                std::lock_guard<std::mutex> lk(impl->bundleMutex);
                impl->provBoard[provstatus::PROV_GIRO] = s0;
                impl->provBoard[provstatus::PROV_KC2G] = s1;
                impl->provBoard[provstatus::PROV_DIAS] = s2;
                impl->provBoard[provstatus::PROV_EBRO] = s3;
                impl->provBoard[provstatus::PROV_WSPR] = s4;
                impl->provBoard[provstatus::PROV_ENLIL] = s5;
                impl->provBoard[provstatus::PROV_NWS] = s6;
                impl->provBoard[provstatus::PROV_FLR] = s7;
                impl->provBoard[provstatus::PROV_LASCO] = s8;
                impl->provBoard[provstatus::PROV_DRAP] = s9;
                impl->provBoard[provstatus::PROV_TLE] = s10;
                impl->provBoard[provstatus::PROV_VOYAGER] = s11;
                impl->provBoard[provstatus::PROV_RBE] = s12;
                impl->provBoard[provstatus::PROV_AE] = s13;
                for (int i = 0; i < (int)provstatus::PROV_COUNT; i++)
                    impl->provCopy[i] = impl->provBoard[i];
            }
        }
        std::vector<provstatus::Row> prows = provstatus::buildRows(
            impl->provCopy, (size_t)provstatus::PROV_COUNT, nowUtcPS);
        if (ImGui::BeginTable("provstatus", 4,
                              ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg)) {
            // Anchos fijos para Provider/State/Data: con el autoajuste el
            // encabezado "Provider" se recortaba (el ancho lo fijaban las
            // celdas, no el titulo) y la columna Data bailaba al cambiar la
            // edad. El motivo se queda con el resto.
            ImGui::TableSetupColumn("Provider", ImGuiTableColumnFlags_WidthFixed,
                                    95.0f);
            ImGui::TableSetupColumn("State", ImGuiTableColumnFlags_WidthFixed,
                                    140.0f);
            // Data y Reason se reparten el resto: con Data fija, el ETA del
            // ENLIL ("arrived 1 d 18 h ago - 20 sims · 20 s") se recortaba.
            ImGui::TableSetupColumn("Data", ImGuiTableColumnFlags_WidthStretch,
                                    0.45f);
            ImGui::TableSetupColumn("Reason", ImGuiTableColumnFlags_WidthStretch,
                                    0.55f);
            ImGui::TableHeadersRow();
            for (size_t i = 0; i < prows.size(); i++) {
                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0);
                ImGui::TextUnformatted(prows[i].provider.c_str());
                ImGui::TableSetColumnIndex(1);
                // Color por estado (mismo criterio que los badges del resto de
                // la UI): verde ok, ambar espera, naranja viejo, rojo fallo.
                ImVec4 col(0.70f, 0.70f, 0.70f, 1.0f);
                switch (prows[i].state) {
                    case provstatus::State::Ok: col = ImVec4(0.60f, 0.90f, 0.60f, 1.0f); break;
                    case provstatus::State::Degraded: col = ImVec4(0.95f, 0.80f, 0.35f, 1.0f); break;
                    case provstatus::State::Stale: col = ImVec4(1.00f, 0.65f, 0.30f, 1.0f); break;
                    case provstatus::State::Failed: col = ImVec4(1.00f, 0.45f, 0.45f, 1.0f); break;
                    case provstatus::State::RateLimited: col = ImVec4(1.00f, 0.40f, 0.70f, 1.0f); break;
                    case provstatus::State::Off: break;
                }
                ImGui::TextColored(col, "%s", prows[i].stateText.c_str());
                ImGui::TableSetColumnIndex(2);
                ImGui::TextUnformatted(prows[i].data.c_str());
                if (ImGui::IsItemHovered())
                    ImGui::SetItemTooltip("%s", prows[i].data.c_str());
                ImGui::TableSetColumnIndex(3);
                ImGui::TextUnformatted(prows[i].reason.c_str());
                if (ImGui::IsItemHovered())
                    ImGui::SetItemTooltip("%s", prows[i].reason.c_str());
            }
            ImGui::EndTable();
        }
    }
        ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Globe")) {
    ImGui::Checkbox("Earth", &impl->showEarth);
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Earth globe with day/night texture driven by the solar position.");
    if (ImGui::SliderFloat("Night light", &impl->nightLevel, 0.05f, 1.0f)) {
        impl->nightLevel = glm::clamp(impl->nightLevel, 0.05f, 1.0f);
    }
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Brightness of the night side (NASA Black Marble city lights). Raise it if the lights are dim on your monitor.");
    if (ImGui::SliderFloat("Clouds", &impl->cloudAmt, 0.0f, 1.0f)) {
        impl->cloudAmt = glm::clamp(impl->cloudAmt, 0.0f, 1.0f);
    }
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("DECORATIVE ONLY: procedural animated cloud cover (seamless noise drifting with time). Not a weather product, not satellite imagery, and not driven by any measured cloud data. 0 = clear sky.");
    ImGui::Checkbox("Atmosphere", &impl->showAtmosphere);
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Rayleigh/Mie atmosphere (single scattering): blue daytime limb, red ring at the terminator, aerial perspective + cloud shadows on Earth.");
    // M6 (plan 9.4): toggle de calidad + slider de intensidad junto al
    // checkbox (P5). atmoQuality/atmoIntensity persisten (saveSettings).
    const char* atmoQ[] = { "High (raymarch)", "LUT (fast)" };
    if (ImGui::Combo("Atmo quality", &impl->atmoQuality, atmoQ, 2)) {
        impl->atmoQuality = glm::clamp(impl->atmoQuality, 0, 1);
    }
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("High: 14x5 raymarch per pixel. LUT: 12 view samples + baked transmittance table (iGPU friendly).");
    ImGui::Checkbox("Physical sky (V4)", &impl->physicalSkyEnabled);
    if (ImGui::IsItemHovered())
        ImGui::SetItemTooltip("DW.42 V4: off by default = original atmosphere. On = mode 2: 16 LUT samples plus a declared parametric multi-scatter term (an approximate Bruneton/Hillaire look, NOT the full model). No new FBO.");
    if (ImGui::SliderFloat("Atmo intensity", &impl->atmoIntensity, 0.25f, 2.0f, "%.2f")) {
        impl->atmoIntensity = glm::clamp(impl->atmoIntensity, 0.25f, 2.0f);
    }
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Atmosphere brightness multiplier (default 1.0).");
    ImGui::Checkbox("Stars", &impl->showStars);
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Starfield background. Decorative only.");
    ImGui::Checkbox("Terminator", &impl->terminatorVisible);
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Thin ring on the day/night boundary (follows the real sun). Turn off if you prefer a clean globe.");
    bool sunWas = impl->sunVisible;
    ImGui::Checkbox("Sun", &impl->sunVisible);  // M11 (N2: abrir patea)
    if (impl->sunVisible && !sunWas) impl->sdoKick.store(true);
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("SDO solar disk (HMI/AIA-304) with active regions. Downloads only while open (1 JPG/15 min).");

    // (Release-prep: cartoon solar retirado — 6 manchas fijas simuladas;
    // el dato real vive en la ventana Sun M11.)

    ImGui::Separator();
    ImGui::Text("Sun: %.2f, %.2f, %.2f", impl->sunDirection.x, impl->sunDirection.y, impl->sunDirection.z);
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Subsolar direction (computed). Defines day/night and the terminator.");
    {
        // Reloj verificador dia/noche: UTC + punto subsolar en el marco del globo.
        std::time_t nowT = std::time(nullptr);
        std::tm g;
#ifdef _WIN32
        gmtime_s(&g, &nowT);
#else
        gmtime_r(&nowT, &g);
#endif
        char cbuf[32] = "--:--:--";
        strftime(cbuf, sizeof(cbuf), "%H:%M:%S UTC", &g);
        glm::vec3 sd = glm::normalize(impl->sunDirection);
        float slat = glm::degrees(asinf(glm::clamp(sd.y, -1.0f, 1.0f)));
        float slon = glm::degrees(atan2f(sd.z, -sd.x));
        ImGui::Text("%s  sub %+.1f, %+.1f", cbuf, slat, slon);
        if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("UTC clock and subsolar point (lat, lon). Sanity check: at 12:00 UTC lon ~0 (Greenwich noon), at 00:00 UTC lon ~180. If the terminator disagrees, the sun math is wrong.");
    }
        ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Ionosphere")) {
    ImGui::Separator();
    ImGui::Text("Ionosphere");
    HelpMarker("Color shell over the globe. Pick the variable (real TEC or GIRO/HF interpolations) and it is painted with its colormap.");
    // Variable de la capa de colores esferica (Seccion A + Fase 5 + M-IRTAM-F2 P4 + B0B1):
    // TEC / GIRO (foF2,MUF,hmF2,NmF2) / Radio (LUF,FOT,Spread-F) / IRTAM (foF2,hmF2,B0,B1 retrospectivos).
    const char* mapVars[] = { "TEC", "foF2", "MUF", "hmF2", "NmF2", "LUF", "FOT", "Spread-F", "IRTAM foF2", "IRTAM hmF2", "IRTAM B0", "IRTAM B1" };
    if (ImGui::Combo("Variable", &impl->mapVariable, mapVars, 12)) {
        applyColorLayer();
    }
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("TEC: electron content (TECU, NOAA GloTEC).\nfoF2: F2-layer critical frequency (MHz, GIRO).\nMUF: max usable at 3000 km (MHz, GIRO).\nhmF2: F2 peak height (km, GIRO).\nNmF2: F2 peak density (e/m3, from foF2).\nLUF: lowest usable (MHz, ITU-style derived).\nFOT: optimum working = 0.85*MUF (MHz).\nSpread-F: % spread-echo occurrence (diverging).\nIRTAM foF2/hmF2: retrospective IRTAM grids (MHz/km, gambit-coeffs, lag ~3 d).\nIRTAM B0/B1: bottomside thickness/shape (km/[], gambit-coeffs, lag ~3 d).");
    // M-IRTAM-F2 (P4 cond. 3 + P5): badge DATA-age desde el cache P2.
    // Fuente = TOV del bucket (red line); visibilidad = solo con capa IRTAM.
    // Edad andante: se calcula AL PINTAR con el reloj de lectura (E10).
    // P5: estado textual honesto via irtamstate (motivo en linea, no solo
    // tooltip) + nota frozen-declarada en replay (C9).
    // F2-B0B1-R1 Q3: badge para 8-11; B0/B1 exigen ademas su grid presente
    // (par ausente = ausente); DATA-age y valid los gobierna F/H (Q1).
    // M-irtam-replay-A (ruling R1 Q5.3): en replay el badge nombra el TOV
    // MUESTREADO (no el fresco) via badgeSampled.
    if ((impl->mapVariable >= 8 && impl->mapVariable <= 9) ||
        (impl->mapVariable >= 10 && impl->mapVariable <= 11)) {
        const char* ipName = (impl->mapVariable == 8)    ? "foF2"
                             : (impl->mapVariable == 9)  ? "hmF2"
                             : (impl->mapVariable == 10) ? "B0"
                                                         : "B1";
        auto ib = impl->getIrtam();
        const double nowUtc = (double)std::time(nullptr);
        const double ageMin = (ib && ib->dataEpoch > 0.0)
            ? (nowUtc - ib->dataEpoch) / 60.0 : -1.0;
        bool bValid = (ib && ib->valid);
        if (ib && (impl->mapVariable == 10 || impl->mapVariable == 11)) {
            const GridData& src =
                (impl->mapVariable == 10) ? ib->b0 : ib->b1;
            if (src.values.empty() || !src.valid) bValid = false;
        }
        const std::string bErr = ib ? ib->error : "";
        std::string line;
        bool dimmed = !bValid || ageMin < 0.0;
        if (impl->replayMode && impl->replayEpoch > 0.0) {
            // M-irtam-replay-024: lectura bajo handoff corto (el worker
            // escribe la muestra; solo escalares, sin espera).
            // M-irtam-replay-028: el badge nombra el TOV del bracket MAS
            // CERCANO al cursor (la imagen es el lerp ahi).
            double sTov = 0.0;
            bool sCl = false, sHave = false;
            {
                std::lock_guard<std::mutex> lk(impl->irtamSampleMutex);
                const auto& s = impl->irtamSample_;
                const int wantPair =
                    (impl->mapVariable == 10 || impl->mapVariable == 11)
                        ? 1
                        : 0;
                if (s.have && s.pairKind == wantPair && s.t1 > s.t0) {
                    const double e = impl->replayEpoch;
                    sTov = (e - s.t0 < s.t1 - e) ? s.t0 : s.t1;
                    sCl = s.clamped;
                    sHave = true;
                }
            }
            if (sHave) {
                line = irtamstate::badgeSampled(ipName, sTov, nowUtc, sCl);
                dimmed = false;
            } else {
                line = irtamstate::badgeSampled(ipName, 0.0, nowUtc, false);
                dimmed = true;
            }
        } else {
            line = irtamstate::badgeLine(ipName, bValid,
                                         ib ? ib->dataEpoch : 0.0, bErr,
                                         ageMin, impl->replayMode);
        }
        if (dimmed) {
            ImGui::TextDisabled("%s", line.c_str());
        } else {
            ImGui::Text("%s", line.c_str());
        }
        if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("DATA-age of the gambit-coeffs bucket (message TOV, not fetch time). 46x45 grid evaluated in P1b.");
    }
    bool showTEC = impl->tecVisible;
    if (ImGui::Checkbox("Color Layer", &showTEC)) {
        impl->tecVisible = showTEC;
        impl->tecLayer.setVisible(showTEC);
    }
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Shows/hides the spherical color layer (the variable selected above).");
    // Colormap manual: sobreescribe el automatico de cualquier variable. Con el fix
    // en GridLayer::setColormap, el cambio se refleja al instante.
    const char* colormaps[] = { "viridis", "inferno", "plasma", "turbo" };
    if (ImGui::Combo("Colormap", &impl->manualColormap, colormaps, 4)) {
        impl->colormapOverride = true;
        impl->tecLayer.setColormap(colormaps[impl->manualColormap & 3]);
    }
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Color palette. Each variable has its own by default (Auto); picking one enables manual override.");
    ImGui::SameLine();
    if (ImGui::Button("Auto")) {   // restablecer el colormap automatico de la variable
        impl->colormapOverride = false;
        applyColorLayer();
    }
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Back to the variable's automatic colormap (TEC=viridis, foF2/LUF=plasma, MUF/FOT=inferno, hmF2/NmF2/Spread-F=turbo).");
    if (impl->colormapOverride) ImGui::TextColored(ImVec4(0.7f,0.9f,0.7f,1), "Manual override ON");
    if (ImGui::SliderFloat("Altitude (km)", &impl->altKm, 100.0f, 800.0f)) {
        impl->altKm = glm::clamp(impl->altKm, 100.0f, 800.0f);
        applyAltitudes();
        impl->hfCircuitDirty = true;   // M9fix: rebuild del apice en el mismo frame (sigue al slider de capa)
    }
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Height of the color shell above the surface (100-800 km). The outer shell follows +0.025. Visual only. The HF ray apex follows this (offset over h').");
    if (ImGui::SliderFloat("Layer opacity", &impl->tecOpacity, 0.0f, 2.0f)) {
        impl->tecLayer.setOpacity(impl->tecOpacity);
    }
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Opacity of the main color layer (TEC, foF2, MUF, hmF2, NmF2, LUF, FOT or Spread-F — whichever is selected).");
    // ---- Relieve 3D estilo volumetric (imagen 1) ----
    if (ImGui::Checkbox("3D relief", &impl->reliefOn)) {
        applyRelief();
    }
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Deform the shell in radius by the local value (like the storm-time volumetric renders): highs bulge outward, lows hug the globe.");
    if (ImGui::SliderFloat("Relief amp", &impl->reliefAmp, 0.0f, 0.10f)) {
        impl->reliefAmp = glm::clamp(impl->reliefAmp, 0.0f, 0.10f);
        applyRelief();
    }
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Base relief amplitude in Earth radii (globe = 1.0). 0.025 is subtle, 0.06 dramatic.");
    if (ImGui::Checkbox("Storm swell (Kp)", &impl->stormSwell)) {
        applyRelief();
    }
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Scale relief by (1 + Kp/6): the shell visibly breathes with geomagnetic activity.");
    if (ImGui::Checkbox("Outer shell", &impl->outerShell)) {
        impl->shellLayer.setVisible(impl->outerShell);
    }
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Second nested isosurface (+0.025 radius) sharing the same grid and variable.");
    if (ImGui::SliderFloat("Shell opacity", &impl->shellOpacity, 0.0f, 2.0f)) {
        impl->shellOpacity = glm::clamp(impl->shellOpacity, 0.0f, 2.0f);
        impl->shellLayer.setOpacity(impl->shellOpacity);
    }
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Opacity of the outer shell. Visual only.");
    if (ImGui::Combo("Shell colormap", &impl->shellColormap, colormaps, 4)) {
        impl->shellColormap = glm::clamp(impl->shellColormap, 0, 3);
        impl->shellLayer.setColormap(colormaps[impl->shellColormap & 3]);
    }
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Palette of the outer shell (independent from the main layer).");
    if (ImGui::Checkbox("F2 peak shell", &impl->peakShellVisible)) {
        impl->peakShell.setVisible(impl->peakShellVisible);
    }
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("F2 peak extracted from the volume: floats at the real measured hmF2 per column, colored by peak log-density (plasma). Rises and reddens in storms.");
    if (ImGui::Checkbox("Model TEC", &impl->tecColVisible)) {
        impl->tecColShell.setVisible(impl->tecColVisible);
    }
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("TEC model: volume 60-700 km plus NeQuick topside to 20000 km (flat at 300 km for display). Compare against measured GloTEC: ocean/night bias reveals the median background fill.");
    if (ImGui::Checkbox("Volumetric density", &impl->volumeVisible)) {
        impl->volumeLayer.setVisible(impl->volumeVisible);
    }
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Real raymarched electron density Ne(lat, lon, h) rebuilt from station profiles (Chapman + Epstein) every ~5 s. Heavier on the GPU; follows live and replay.");
    ImGui::Checkbox("Limb zoom", &impl->pipVisible);
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Magnifier following the east limb: same framebuffer, x3 zoom, no extra render cost. Shows shell stacking edge-on.");
    ImGui::BeginDisabled(!impl->volumeVisible);
    if (ImGui::SliderFloat("Volume opacity", &impl->volumeOpacity, 0.0f, 2.5f)) {
        impl->volumeOpacity = glm::clamp(impl->volumeOpacity, 0.0f, 2.5f);
        impl->volumeLayer.setOpacityScale(impl->volumeOpacity);
    }
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Brightness of the volumetric rendering. Visual only.");
    const char* volModes[] = { "Density", "Chapman" };
    if (ImGui::Combo("Volume mode", &impl->volumeMode, volModes, 2)) {
        impl->volumeMode = impl->volumeMode & 1;
        impl->volumeLayer.setColorMode(impl->volumeMode);
    }
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Density: continuous viridis scale. Chapman: 4 fixed colors by winning layer (D orange, E green, F1 yellow, F2 cyan), exact boundaries (unfiltered).");
    if (ImGui::Checkbox("Iso bands", &impl->isoBands)) {
        impl->volumeLayer.setIsoBands(impl->isoBands);
    }
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Highlight shells at logNe 10.5/11/11.5 (white bands). Works in both volume modes; needs Volumetric density ON.");
    ImGui::EndDisabled();
    ImGui::Checkbox("Labels", &impl->labelsVisible);
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Floating labels anchored in 3D (station F2 peak, aurora oval, TEC shell) with leader lines.");
    if (ImGui::SliderFloat("Explode", &impl->explodeFactor, 1.0f, 5.0f)) {
        impl->explodeFactor = glm::clamp(impl->explodeFactor, 1.0f, 5.0f);
        applyAltitudes();
        impl->volumeLayer.setExplode(impl->explodeFactor);
        impl->refShells.setExplode(impl->explodeFactor);
        impl->hfCircuitDirty = true;   // M9: rebuild del ribbon en el mismo frame (la altura lo sigue)
    }
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Exploded view: separates shell altitudes to reveal stacking order. x1 = true scale. The HF ray ribbon follows: apex height scales with this; width stays demo-constant (0.0075).");
    if (ImGui::Checkbox("Path slice", &impl->sliceOn)) {
        impl->sliceLayer.setVisible(impl->sliceOn);
        if (!impl->sliceOn) { impl->sliceA.clear(); impl->sliceB.clear(); }
    }
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Vertical Ne(h) curtain with viridis scale. Source below; rebuilt with the volume.");
    const char* sliceSrcs[] = { "Pin+Hover", "Manual A/B", "Fixed point" };
    ImGui::SetNextItemWidth(130.0f);
    ImGui::Combo("Slice src", &impl->sliceSrc, sliceSrcs, 3);
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Curtain endpoints: pinned+hovered stations, manual coordinates, or a fixed ±2° curtain around one point.");
    if (impl->sliceOn && impl->sliceSrc >= 1) {
        ImGui::SliderFloat("A lat", &impl->sliceLatA, -90.0f, 90.0f);
        ImGui::SliderFloat("A lon", &impl->sliceLonA, -180.0f, 180.0f);
        if (impl->sliceSrc == 1) {
            ImGui::SliderFloat("B lat", &impl->sliceLatB, -90.0f, 90.0f);
            ImGui::SliderFloat("B lon", &impl->sliceLonB, -180.0f, 180.0f);
        }
    }
    if (impl->sliceOn) {
        if (!impl->sliceA.empty() && !impl->sliceB.empty() && impl->sliceLayer.hasData()) {
            ImGui::Text("%s -> %s  pk %.1f", impl->sliceA.c_str(), impl->sliceB.c_str(), impl->slicePeakLog);
            if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Path endpoints and peak log10 electron density [m^-3] along it. Higher peak = easier reflection on HF.");
        } else if (impl->sliceSrc == 0) {
            ImGui::TextDisabled("Pin a station (A), hover another (B).");
        } else {
            ImGui::TextDisabled("Waiting for volume...");
        }
    }
    if (ImGui::Checkbox("Ref shells E/F1/F2", &impl->refShellsVisible)) {
        impl->refShells.setVisible(impl->refShellsVisible);
    }
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Reference altitude rings: E fixed at 110 km; F2 follows the measured hmF2 median; F1 is an ESTIMATE at 0.8 x hmF2 (not measured). Height cues only.");

    // ---- GIRO ionosondas (Fase 3) ----
    ImGui::Separator();
    // M4 (P4/P5): estado de red GIRO real (polled/withData/degraded/hist).
    GiroAdapter::GiroNetStatus giroStatus = impl->giro.getNetStatus();
    bool showGIRO = impl->giroStationsVisible;
    if (ImGui::Checkbox("GIRO stations", &showGIRO)) {
        impl->giroStationsVisible = showGIRO;
        impl->ionosondeLayer.setVisible(showGIRO);
    }
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("GIRO network (%d ionosondes in the catalog, %d polled via getbest). Each dot is a station with foF2/MUF/hmF2/NmF2; non-polled ones keep their catalog position without data. Hover the globe for details, click to pin.", impl->giro.getStationCount(), giroStatus.polled);
    const char* giroModes[] = { "foF2 [MHz]", "MUF(D) [MHz]", "hmF2 [km]", "NmF2 [m^-3]" };
    if (ImGui::Combo("Metric", &impl->giroMode, giroModes, 4)) {
        impl->ionosondeLayer.setMode(impl->giroMode);
    }
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Quantity coloring the dots:\nfoF2 = F2 critical frequency (MHz).\nMUF(D) = max usable at 3000 km (MHz).\nhmF2 = F2 peak height (km).\nNmF2 = peak density (e/m3, computed from foF2).");
    if (ImGui::SliderFloat("Point size", &impl->giroPointSize, 3.0f, 30.0f)) {
        impl->giroPointSize = glm::clamp(impl->giroPointSize, 3.0f, 30.0f);
        impl->ionosondeLayer.setPointSize(impl->giroPointSize);
    }
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Dot size in pixels. Visual only.");
    if (impl->ionosondeLayer.isFetching()) {
        ImGui::TextColored(ImVec4(1, 1, 0, 1), "Fetching GIRO... %d%%", impl->ionosondeLayer.getProgress());
    } else {
        float minV, maxV;
        impl->ionosondeLayer.getActiveRange(minV, maxV);
        ImGui::Text("GIRO: %d/%d polled w/ data (%d pts shown)", giroStatus.withData,
                    giroStatus.polled, impl->ionosondeLayer.getStationCount());
        ImGui::Text("Range: %.2f .. %.2f", minV, maxV);
    }
    if (giroStatus.degraded > 0) {
        // M4 (7.2): estaciones en backoff (429/fallo) — reintento proximo.
        ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.3f, 1.0f),
            "GIRO: rate-limited, retry %.0f min", giroStatus.retryInMin);
        if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Some stations failed (429/timeout): their refresh interval doubles up to 30 min until success. Their last good data is kept.");
    }
    // M4R-A (FASE A): badge de fuente + estado y atribucion del failover.
    if (impl->ionSourceMode.load() == Impl::SRC_KC2G_FALLBACK) {
        Kc2gAdapter::Kc2gStatus ks = impl->kc2g.getStatus();
        // FASE B (P4): edad viva al pintar — now menos el timeUtc de la
        // fila gridUsable mas fresca (recorre samples_ bajo lock). Misma
        // enmienda semantica que cerro M12/N3-read: la edad es del DATO
        // contra el reloj de LECTURA. El status queda como metrica de
        // fetch (diagnostico).
        const double liveAge =
            impl->kc2g.freshestAgeMinLive((double)std::time(nullptr));
        ImGui::TextColored(ImVec4(0.9f, 0.75f, 0.3f, 1.0f),
            "Source: kc2g-fallback (%d/%d st, freshest %.0f min)",
            ks.panelUsable, ks.rows, liveAge < 0.0 ? 0.0 : liveAge);
        if (ImGui::IsItemHovered()) ImGui::SetItemTooltip(
            "GIRO (lgdc.uml.edu) is failing or rate-limited: automatic failover to the prop.kc2g.com redistribution (101 stations; GIRO data with permission, WWROF-supported, plus eSWua/INGV and NOAA feeds). One request per cycle, only while GIRO fails. Rows older than 6 h stay out of the maps; up to 24 h they only feed panels, marked stale. EG931 is excluded from maps (NOAA feed frozen since 2024).");
        ImGui::TextDisabled("Data: GIRO/WWROF via kc2g + eSWua/INGV");
        if (ImGui::IsItemHovered()) ImGui::SetItemTooltip(
            "Attribution per KC2G's acknowledgment page and GIRO Rules of the Road: GIRO community data, CC BY-NC-SA 4.0 (non-commercial educational use). Please cite: Reinisch, B. W., and I. A. Galkin, Global ionospheric radio observatory (GIRO), Earth, Planets and Space, 63, 377-381, doi:10.5047/eps.2011.03.001, 2011.");
    } else if (impl->ionSourceMode.load() == Impl::SRC_MODEL) {
        ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f), "Source: model (no live GIRO/kc2g)");
        if (ImGui::IsItemHovered()) ImGui::SetItemTooltip(
            "Neither GIRO (lgdc) nor the kc2g failover has fresh station data: the maps and the HF guide fall back to the climatological model / global medians (M5 net).");
    }
    {
        int nDias = impl->dias.getStationCount();
        if (impl->dias.isFetching()) {
            ImGui::TextColored(ImVec4(1, 1, 0, 1), "Fetching DIAS...");
        } else if (nDias > 0) {
            ImGui::Text("DIAS: %d pts (EU)", nDias);
        } else if (!impl->dias.getErrorMessage().empty()) {
            ImGui::TextDisabled("DIAS: %s", impl->dias.getErrorMessage().c_str());
        } else {
            ImGui::TextDisabled("DIAS: waiting for data...");
        }
        if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("DIAS Ionostream (NOA Athens): full EU profiles over plain HTTPS (no FTP). Fills stations missing in GIRO; GIRO wins ties. EB040 does not flow here (verified).");
    }

    // ---- Faraday rotation (Fase 5): vectores 3D GL_LINES sobre la esfera ----
    ImGui::Separator();
    bool showFar = impl->faradayVisible;
    if (ImGui::Checkbox("Faraday rotation", &showFar)) {
        impl->faradayVisible = showFar;
        impl->faradayLayer.setVisible(showFar);
    }
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Rotation of the polarization plane by the ionosphere (deg at 100 MHz). Stronger by day and near the equator. Matters for HF/linear satellites.");
    const char* farModes[] = { "length: value", "length: fixed + color" };
    if (ImGui::Combo("Faraday mode", &impl->faradayMode, farModes, 2)) {
        static const GridData kNoGrid{};
        const GridData& tecg = impl->lastTec ? impl->lastTec->grid : kNoGrid;
        impl->faradayLayer.updateData(tecg, 15.0f,
                                      impl->sunDirection, impl->faradayMode);
    }
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Vector mode: length follows the angle, or fixed length with diverging color only (blue=low, red=high).");
    if (ImGui::SliderFloat("Faraday scale", &impl->faradayScale, 0.2f, 4.0f)) {
        impl->faradayLayer.setScale(impl->faradayScale);
    }
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Vector length multiplier. Visual only.");
    ImGui::Text("Vectors: %d", impl->faradayLayer.getVectorCount());
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Number of vectors drawn (7x12 grid).");
    ImGui::Separator();
    auto tecStatusB = impl->getTec();
    if (tecStatusB && tecStatusB->grid.valid) {
        if (tecStatusB->fromCache && !tecStatusB->simulated) {
            char tcbuf[16] = "--:--";
            {
                std::time_t tt = (std::time_t)tecStatusB->grid.timestamp;
                std::tm gg;
#ifdef _WIN32
                gmtime_s(&gg, &tt);
#else
                gmtime_r(&tt, &gg);
#endif
                strftime(tcbuf, sizeof(tcbuf), "%H:%M", &gg);
            }
            ImGui::TextColored(ImVec4(0.55f, 0.85f, 1.0f, 1.0f), "TEC: cache %s UTC (%dx%d)",
                tcbuf, tecStatusB->grid.width, tecStatusB->grid.height);
            if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Cached GloTEC grid from disk (M10): real data from a previous session. Live download replaces it automatically; frames older than tecCacheMaxAgeH feed replay only.");
        } else if (tecStatusB->simulated) {
            ImGui::TextColored(ImVec4(1.0f, 0.7f, 0.2f, 1.0f), "TEC: %dx%d (MOCK offline)",
                tecStatusB->grid.width, tecStatusB->grid.height);
            if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Simulated diurnal pattern (EsaAdapter): GloTEC unreachable. Switches to real data automatically when the download succeeds.");
        } else {
            char tgbuf[16] = "--:--";
            {
                std::time_t tt = (std::time_t)tecStatusB->grid.timestamp;
                std::tm gg;
#ifdef _WIN32
                gmtime_s(&gg, &tt);
#else
                gmtime_r(&tt, &gg);
#endif
                strftime(tgbuf, sizeof(tgbuf), "%H:%M", &gg);
            }
            ImGui::Text("TEC: %dx%d GloTEC %s (+%.0fs)", tecStatusB->grid.width, tecStatusB->grid.height, tgbuf,
                fmax(0.0, difftime(std::time(nullptr), (std::time_t)tecStatusB->grid.timestamp)));
            if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Real GloTEC grid (NOAA SWPC) with its data time (UTC) and age ticking every second.");
            ImGui::Text("Source: NOAA SWPC GloTEC");
        }
    } else {
        ImGui::TextDisabled("TEC: waiting for data...");
    }
        ImGui::EndMenu();
        }
    auto idxB = impl->getIndices();
    static const IndexSnapshot kNoSnap{};
    static const std::vector<IndexHistoryPoint> kNoKp{}, kNoDst{}, kNoF107{}, kNoSsn{};
    const IndexSnapshot& sw = idxB ? idxB->snap : kNoSnap;
        if (ImGui::BeginMenu("Space Weather")) {
    ImGui::TextWrapped("Kp / Ap / Dst / F10.7 / SSN  (NOAA SWPC)");
    HelpMarker("Live space weather indices (NOAA SWPC): Kp geomagnetic storms 0-9, Dst equatorial ring current, F10.7 solar flux, Ap planetary index, SSN sunspots. Any field offline falls back to mock.");
    if (sw.simulated)
        ImGui::TextColored(ImVec4(1.0f, 0.7f, 0.2f, 1.0f), "(simulated: offline)");
    else
        ImGui::TextColored(ImVec4(0.5f, 1.0f, 0.5f, 1.0f), "(NOAA live)");

    // Kp medidor con color G-scale
    int gScale = (int)std::floor(sw.kp);
    ImVec4 kpCol(0.3f, 0.9f, 0.3f, 1.0f);
    if (sw.kp >= 5)       kpCol = ImVec4(1.0f, 0.8f, 0.0f, 1.0f);
    if (sw.kp >= 7)       kpCol = ImVec4(0.9f, 0.4f, 0.0f, 1.0f);
    if (sw.kp >= 8)       kpCol = ImVec4(0.9f, 0.1f, 0.1f, 1.0f);
    ImGui::TextColored(kpCol, "Kp: %.1f  (G%d)", sw.kp, gScale);
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Planetary Kp 0-9 (3h). >=5 G1 storm, >=7 strong G3, >=8 severe G4. Degrades HF and GPS.");
    ImGui::SameLine();
    ImGui::ProgressBar(sw.kp / 9.0f, ImVec2(0, 0), "");
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Kp normalized 0-9.");

    // Dst con umbrales de tormenta
    ImVec4 dstCol(0.3f, 0.9f, 0.3f, 1.0f);
    if (sw.dst < -50)  dstCol = ImVec4(1.0f, 0.8f, 0.0f, 1.0f);
    if (sw.dst < -100) dstCol = ImVec4(0.9f, 0.1f, 0.1f, 1.0f);
    ImGui::TextColored(dstCol, "Dst: %.0f nT", sw.dst);
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Dst: ring current (nT). <-50 moderate, <-100 intense, <-200 extreme. Drops in the storm main phase.");

    ImGui::Text("F10.7: %.0f SFU", sw.f107);
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Solar flux at 10.7 cm (SFU). EUV proxy: <80 minimum, ~100 moderate, >150 high. Raises MUF/TEC.");
    ImGui::Text("Ap: %.0f nT", sw.ap);
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Daily planetary Ap (nT, from Kp). <10 quiet, >30 active, >50 storm.");
    ImGui::Text("SSN: %.0f", sw.ssn);
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Sunspot Number. Cycle 25 peak ~100-150. Higher SSN means higher MUF/FOT.");
    {
        auto xB = impl->getXray();
        if (xB && xB->latest.valid) {
            const XraySample& xr = xB->latest;
            ImGui::Text("X-ray: %c%.1f (%.0e W/m2)", xr.fclass, xr.fsub, (double)xr.flux);
            if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("GOES X-ray flux, 0.1-0.8 nm band (dayside D-layer driver). M/X flares switch on daytime absorption on low bands.");
        } else {
            ImGui::TextDisabled("X-ray: waiting for data...");
        }
    }

    ImGui::Separator();
    ImGui::Text("Trends");
    HelpMarker("Kp/Dst: recent intraday samples (1-min cadence). F10.7: 45-day daily outlook (day 0 = today). SSN: last 30 daily observed.");
    std::vector<float> kpVals;   for (auto& p : (idxB ? idxB->kp : kNoKp))   kpVals.push_back(p.value);
    std::vector<float> dstVals;  for (auto& p : (idxB ? idxB->dst : kNoDst))  dstVals.push_back(p.value);
    std::vector<float> f107Vals; for (auto& p : (idxB ? idxB->f107 : kNoF107)) f107Vals.push_back(p.value);
    std::vector<float> ssnVals;  for (auto& p : (idxB ? idxB->ssn : kNoSsn))  ssnVals.push_back(p.value);
    if (!kpVals.empty())   ImGui::PlotLines("Kp",   kpVals.data(),   (int)kpVals.size(),   0, nullptr, 0.0f, 9.0f, ImVec2(190, 30));
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Kp recent hours (estimated_kp, 0-9).");
    if (!dstVals.empty())  ImGui::PlotLines("Dst",  dstVals.data(),  (int)dstVals.size(),  0, nullptr, -80.0f, 10.0f, ImVec2(190, 30));
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Dst recent hours (nT). Valleys mark storm passages.");
    if (!f107Vals.empty()) ImGui::PlotLines("F10.7", f107Vals.data(), (int)f107Vals.size(), 0, nullptr, 0.0f, 250.0f, ImVec2(190, 30));
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("F10.7 daily: 45-day outlook, day 0 = today (SFU).");
    if (!ssnVals.empty())  ImGui::PlotLines("SSN",  ssnVals.data(),  (int)ssnVals.size(),  0, nullptr, 0.0f, 300.0f, ImVec2(190, 30));
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("SSN daily observed, last 30 days.");

    if (!sw.error.empty()) {
        ImGui::Separator();
        ImGui::TextColored(ImVec4(1.0f, 0.4f, 0.4f, 1.0f), "Error: %s", sw.error.c_str());
    }

    // ---- Viento solar (Fase 4) ----
    ImGui::Separator();
    auto windB = impl->getWind();
    static const SolarWindSample kNoWind{};
    static const std::vector<SolarWindHistoryPoint> kNoBz{};
    static const std::string kNoErr{};
    const SolarWindSample& swl = windB ? windB->latest : kNoWind;
    const bool windSim = windB ? windB->simulated : true;
    const std::string& windErr = windB ? windB->error : kNoErr;
    const auto& bzh = windB ? windB->bzHist : kNoBz;
    bool showSW = impl->swArrowsVisible;
    if (ImGui::Checkbox("Solar wind", &showSW)) {
        impl->swArrowsVisible = showSW;
        impl->solarWindLayer.setVisible(showSW);
    }
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("3D arrows of the solar flow (NOAA RTSW). Direction subsolar -> antisolar, length follows speed. Values are propagated from L1 by x/v (~25-62 min); if no sample has arrived yet the declared module defaults are used (propagation pending).");
    if (impl->lastWind && !impl->lastWind->fullHist.empty()) {
        const double hudNowWall = (double)std::time(nullptr);
        const swdelay::DelayedWind hudDw =
            swdelay::sampleAt(impl->lastWind->fullHist, hudNowWall);
        if (hudDw.available)
            ImGui::Text("L1 x/v: %.0f min (v=%.0f km/s)",
                        hudDw.travelSec / 60.0, hudDw.sample.speed);
        else
            ImGui::TextDisabled("L1 propagation pending (x/v, travel %.0f min)",
                                hudDw.travelSec / 60.0);
    }
    const char* swModes[] = { "color: speed+Bz+density", "color: Bz (red N / blue S)" };
    if (ImGui::Combo("Arrow color", &impl->swArrowMode, swModes, 2)) {
        impl->solarWindLayer.updateArrowData(swl.speed, swl.bz, swl.density, impl->sunDirection, impl->swArrowMode);
    }
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Arrow color: web ramp (speed drives the hue, southward Bz pushes it warmer, density raises the brightness) or Bz only (red=north, blue=south/geoeffective).");
    if (ImGui::SliderFloat("Arrow scale", &impl->swArrowScale, 0.2f, 4.0f)) {
        impl->solarWindLayer.setArrowScale(impl->swArrowScale);
    }
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Arrow length multiplier. Visual only.");
    ImGui::Text("Speed: %.0f km/s", swl.speed);
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Solar wind speed (NOAA RTSW wind_1m, proton_speed). Calm ~350-450 km/s, CME >600.");
    ImGui::Text("Density: %.1f cm^-3", swl.density);
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Proton density (NOAA RTSW wind_1m). Rises in sheaths/CMEs.");
    ImVec4 bzCol = swl.bz >= 0 ? ImVec4(1.0f, 0.3f, 0.3f, 1.0f) : ImVec4(0.3f, 0.5f, 1.0f, 1.0f);
    ImGui::TextColored(bzCol, "Bz: %+.1f nT  (%s)", swl.bz, swl.bz >= 0 ? "north" : "south");
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("IMF Bz GSM (NOAA RTSW mag_1m). Southward (negative) means reconnection; sustained < -10 nT likely storms.");
    ImGui::ProgressBar(glm::clamp((swl.speed - 200.0f) / 800.0f, 0.0f, 1.0f), ImVec2(0, 0), "speed");
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Speed normalized to 200-1000 km/s.");
    if (swl.valid && windSim)
        ImGui::TextColored(ImVec4(1.0f, 0.7f, 0.2f, 1.0f), "(simulated: offline)");
    else if (swl.valid && !windSim)
        ImGui::TextColored(ImVec4(0.5f, 1.0f, 0.5f, 1.0f), "(NOAA live)");
    if (!windErr.empty())
        ImGui::TextColored(ImVec4(1.0f, 0.4f, 0.4f, 1.0f), "Error: %s", windErr.c_str());

    // Mini-grafica temporal de Bz (ultimas 24h).
    std::vector<float> bzVals;
    for (const auto& h : bzh) bzVals.push_back(h.value);
    if (!bzVals.empty()) {
        ImGui::Text("Bz last 24h");
        if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Bz history ~24h (NOAA RTSW). Dips below -10 nT mean a possible geomagnetic storm.");
        ImGui::PlotLines("Bz", bzVals.data(), (int)bzVals.size(), 0, nullptr, -15.0f, 15.0f, ImVec2(190, 40));
    }

    // ---- Aurora oval (NOAA Ovation): green overlay, both hemispheres ----
    ImGui::Separator();
    bool showAur = impl->auroraVisible;
    if (ImGui::Checkbox("Aurora oval", &showAur)) {
        impl->auroraVisible = showAur;
        impl->auroraLayer.setVisible(showAur);
    }
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("NOAA Ovation auroral oval forecast (~30-90 min ahead). Green shell at ~110 km over both poles. Brightens and expands toward the equator during storms (high AE/Kp).");
    if (ImGui::SliderFloat("Aurora opacity", &impl->aurOpacity, 0.0f, 1.5f)) {
        impl->aurOpacity = glm::clamp(impl->aurOpacity, 0.0f, 1.5f);
        impl->auroraLayer.setOpacity(impl->aurOpacity);
    }
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Opacity of the aurora overlay. Visual only.");
    bool curtains = impl->auroraCurtainsEnabled;
    if (ImGui::Checkbox("Aurora curtains (100-250 km)", &curtains)) {
        impl->auroraCurtainsEnabled = curtains;
        impl->auroraCurtains.setVisible(curtains);
    }
    if (ImGui::IsItemHovered())
        ImGui::SetItemTooltip("DW.28 V7: off by default. On = one curtain per NOAA Ovation cell above 8, from 100 to 250 km, tilted along the IGRF-14 dipole field (Earth frame). Three declared bands: 557.7 nm green, 630.0 nm red and N2+ violet at the lower border. Visual parameterisation, not a radiative-emission model. The flat oval layer is unchanged.");
    ImGui::TextDisabled("curtains: %d (Ovation max %.0f, epoch %.0f)",
                        impl->auroraCurtains.curtainCount(),
                        impl->auroraCurtains.gridMax(),
                        impl->auroraCurtains.gridTimestamp());
    ImGui::Checkbox("D-layer (80 km)", &impl->dLayerEnabled);
    if (ImGui::IsItemHovered())
        ImGui::SetItemTooltip("DW.29 V10a: off by default. On = amber shell at 80 km with opacity from solar illumination times XrayAdapter::flareFactor (single source). Visual proxy only: the Sauer-Wilkinson LUF/SID calculation is untouched.");
    ImGui::Checkbox("Es 3D (foEs > 2 MHz)", &impl->es3dEnabled);
    if (ImGui::IsItemHovered())
        ImGui::SetItemTooltip("DW.29 V10a: off by default. On = one patch per GIRO station with foEs > 2 MHz at hEs (or 110 km), coloured by foEs. Visualises the measurement; it does not predict Es.");
    ImGui::TextDisabled("Es patches: %d (foEs max %.1f)",
                        impl->lowerLayers.esPatchCount(),
                        impl->lowerLayers.esMaxFoEs());
    ImGui::Checkbox("Plasmasphere (L/kp)", &impl->plasmaEnabled);
    if (ImGui::IsItemHovered())
        ImGui::SetItemTooltip("DW.30 V10b: off by default. Visual proxy shell scaled by L_pp = 5.6 - 0.46*Kp, brighter on the dayside. Not an electron-density model.");
    ImGui::Checkbox("Anomaly +-15 magnetic", &impl->anomalyEnabled);
    if (ImGui::IsItemHovered())
        ImGui::SetItemTooltip("DW.30 V10b: off by default. Two Gaussian crests at +-15 deg magnetic latitude (IGRF-14 axis, Earth frame) at 300 km, modulated by live TEC. Parametric, not measured foF2.");
    ImGui::Checkbox("TOI wave", &impl->toiEnabled);
    if (ImGui::IsItemHovered())
        ImGui::SetItemTooltip("DW.30 V10b: off by default. Animated analytic travelling wave sin(6*lon - 0.5*t) at 320 km, amplitude from Kp. Animation only: no measured TID data.");
    bool helio = impl->heliosphereView;
    if (ImGui::Checkbox("Heliosphere view (Parker)", &helio)) {
        impl->heliosphereView = helio;
        // Al apagarse se re-clampa la distancia guardada al limite clasico.
        impl->camera.distance = glm::clamp(impl->camera.distance, 1.5f,
                                           helio ? 200.0f : 45.0f);
    }
    if (ImGui::IsItemHovered())
        ImGui::SetItemTooltip("DW.33 V11a: off by default. On extends the camera limit from 45 to 200 R_E and draws 12 analytic Parker spirals (parker:: sidereal omega, v_sw=400 km/s declared, visual compression x0.129 because 1 AU does not fit in R_E). Parametric, not MHD. Turning it off re-clamps the saved distance to 45 R_E.");
    ImGui::Checkbox("Probe markers (illustrative)", &impl->probeMarkersEnabled);
    if (ImGui::IsItemHovered())
        ImGui::SetItemTooltip("DW.34 V11b: off by default. Only if JPL Horizons returned a fix for Voyager 1/2. Markers sit at a COMPRESSED 60/75 R_E with ARBITRARY directions (no RA/Dec from the fix): illustrative, not to scale. Real range is in the Voyager panel.");
    ImGui::Checkbox("Moon crossing (model only)", &impl->moonCrossingEnabled);
    if (ImGui::IsItemHovered())
        ImGui::SetItemTooltip("DW.34 V11b: off by default. Moon at 60 R_E with phase = wall-clock time * 0.02 rad/s. wall-clock, no replay-coherent: in replay the rest of the data moves to another epoch while this marker keeps real time. MODEL ONLY, no JPL ephemeris: it does not claim the real lunar position at this epoch. Direction is illustrative, not a physical ephemeris.");
    auto aurB = impl->getAurora();
    if (aurB && aurB->grid.valid) {
        float amn, amx;
        impl->auroraLayer.getDisplayRange(amn, amx);
        ImGui::Text("Ovation max: %.0f", amx);
        if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Peak auroral intensity in the current Ovation forecast (arbitrary units, higher = brighter oval).");
    } else if (aurB && !aurB->error.empty()) {
        ImGui::TextColored(ImVec4(1.0f, 0.4f, 0.4f, 1.0f), "Aurora: %s", aurB->error.c_str());
    } else {
        ImGui::TextDisabled("Aurora: waiting for data...");
    }
        ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Geospace")) {
    ImGui::TextWrapped("Dst ring / electrojets / grey line");
    HelpMarker("Three overlays ported from the web demo. They reuse data the app already downloads (Dst, AE and the solar ephemeris): no extra network calls. All start OFF.");
    auto rpGeo = impl->getRadio();
    static const RadioPropSample kNoRpGeo{};
    // Lote 5A: el AE de Kyoto (real) manda cuando esta disponible; si no, se
    // declara el proxy por Kp que ya existia.
    const bool aeRealGeo = impl->aeSnap.valid && !impl->aeSnap.samples.empty();
    const float aeGeo = aeRealGeo
                            ? impl->aeSnap.samples.back().ae
                            : ((rpGeo && rpGeo->latest.valid) ? rpGeo->latest.ae : 0.0f);

    bool showDstRing = impl->dstRingVisible;
    if (ImGui::Checkbox("Dst ring", &showDstRing)) {
        impl->dstRingVisible = showDstRing;
        impl->geospace.setDstRingVisible(showDstRing);
    }
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Equatorial ring whose radius closes as Dst drops (web formula: 5.5 + Dst/100, clamped 3.5-6 R_E) and whose color goes blue -> amber -> red with the storm band. The true radius is compressed to 1.25-1.80 R_E so it stays on screen at the default camera distance; the ordering is preserved.");
    ImGui::Text("Dst: %.0f nT  (true r %.1f R_E, drawn %.2f)",
                sw.dst, GeospaceOverlays::dstTrueRadius(sw.dst),
                impl->geospace.getDstDrawnRadius());
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Current Dst and the ring radius before/after the on-screen compression. Dst: >-30 quiet, -50..-30 unsettled, -100..-50 storm, <-100 intense.");

    bool showElectrojet = impl->electrojetVisible;
    if (ImGui::Checkbox("Electrojets", &showElectrojet)) {
        impl->electrojetVisible = showElectrojet;
        impl->geospace.setElectrojetVisible(showElectrojet);
    }
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Two loops at +/-67 deg latitude (~110 km) standing in for the auroral electrojet ovals. Color follows AE: <=100 blue, 100-500 amber, 500-1500 towards white. Radial ticks suggest the current filaments. Geographic latitude (dipole tilt ignored).");
    ImGui::Text("AE: %.0f nT%s", aeGeo, aeRealGeo ? " (Kyoto)" : " (Kp proxy)");
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("AE auroral electrojet index: real Kyoto WDC quicklook when available, otherwise the Kp-derived proxy from the Radio Propagation bundle. Kyoto publishes with a lag of days to ~3 weeks by design; the Provider matrix shows the day served. <100 quiet, >300 substorm, >700 storm.");

    bool showGrey = impl->greylineVisible;
    if (ImGui::Checkbox("Grey line", &showGrey)) {
        impl->greylineVisible = showGrey;
        impl->geospace.setGreylineVisible(showGrey);
    }
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Soft band +/-7.5 deg around the day/night terminator (solar zenith 82.5-97.5 deg), rebuilt from the live sun direction. It marks the twilight highway for HF: paths crossing it can ride the grey line. Purely geometric overlay; the Earth shader is untouched.");
    ImGui::TextDisabled("Band follows the live terminator");

    ImGui::Separator();
    ImGui::TextDisabled("Batch 2 - space-weather geometry");
    HelpMarker("Four more overlays ported from the web demo. Same rules: options start OFF, nothing is downloaded, and anything that is a model rather than a measurement says so in its tooltip. The magnetosphere, the solar wind river and the outer radiation belt are drawn at TRUE scale (R_E), so they only fit when the camera is pulled back.");

    bool showMag = impl->magnetosphereVisible;
    if (ImGui::Checkbox("Magnetosphere", &showMag)) {
        impl->magnetosphereVisible = showMag;
        impl->magnetosphere.setVisible(showMag);
        // Primer encendido con la camara cerca: la magnetopausa arranca en
        // 6-12 R_E y no se veria nada. Se aleja sola (la rueda lo deshace).
        if (showMag && impl->camera.distance < 10.0f) impl->camera.distance = 20.0f;
    }
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Shue-1998 magnetopause wireframe, r0 = [10.22 + 1.29*tanh(0.184*(Bz+8.14))] / Dp^(1/6.6) with Dp = 1.6726e-6*n*v^2, plus IGRF-14 degree-1 dipole field lines at L = 1.5, 2.5, 4.0 and 6.0 (epoch 2025.0, 9.2 deg tilt). Driven by the live solar wind. TRUE scale: the subsolar standoff sits at 6-12 R_E, so turning it on from a close view pulls the camera back automatically. The wireframe stops at theta = 105 deg (the edge of the dayside cavity) and the night-side stretch is a declared v1 parameterisation, not Tsyganenko; the real tail is longer than 20 R_E and is out of scope.");
    bool taa = impl->temporalAccum;
    if (ImGui::Checkbox("Temporal accumulation", &taa)) {
        const bool was = impl->temporalAccum;
        impl->temporalAccum = taa;
        if (was != taa) { impl->temporalResets = 0; impl->temporalClear = true; }
    }
    if (ImGui::IsItemHovered())
        ImGui::SetItemTooltip("DW.22: off by default. On: temporal blend with a clamp to the current frame. History resets when TEC/GIRO/wind dataEpoch advances >600 s, replay jumps >30 s, resize or flag toggle. No depth reprojection: camera motion also clears history to avoid ghosting. HUD shows alpha and reset count.");
    ImGui::TextDisabled("TAA: %s alpha=%.2f reset=%d",
                        impl->temporalAccum ? "ON" : "OFF", 0.90,
                        impl->temporalResets);
    bool thick = impl->thickFieldLines;
    if (ImGui::Checkbox("Thick field lines", &thick)) {
        impl->thickFieldLines = thick;
        impl->magnetosphere.setThickLines(thick);
    }
    if (ImGui::IsItemHovered())
        ImGui::SetItemTooltip("DW.21: thick antialiased field lines via geometry shader. OFF (default) = original 1px GL_LINES and degree-1 dipole; ON = full IGRF-14 coefficients (NMAX=13) for the axis, in Earth frame (magnetopause stays GSM). Model/visual only, no new measurement.");
    bool magV2 = impl->magnetosphereFieldLineV2;
    if (ImGui::Checkbox("Field lines v2 (B_eff model)", &magV2)) {
        impl->magnetosphereFieldLineV2 = magV2;
        impl->magnetosphere.setFieldLineV2(magV2);
    }
    if (ImGui::IsItemHovered())
        ImGui::SetItemTooltip("DW.87 PR3: overlay de lineas de campo modelo (dipolo axial + B_eff*z_SM, 1er orden, no dato medido, B_eff no IMF). OFF por defecto. Sur(-z)=separatriz/cuspide declarada por modelo (clasificacion trazador, no topologia medida). No PASS fisico/visual/global.");
    bool magFunnel = impl->magnetosphereMouthFunnel;
    if (ImGui::Checkbox("Cusp mouth funnel (declared)", &magFunnel)) {
        impl->magnetosphereMouthFunnel = magFunnel;
        impl->magnetosphere.setMouthFunnel(magFunnel);
    }
    if (ImGui::IsItemHovered())
        ImGui::SetItemTooltip("DW.74-DE P1: overlay visual declarado hacia boca cuspide proxy (r0_shue, no medida). No MHD, no campo integrado, no fisica. OFF por defecto. No PASS fisico/visual/global.");
    ImGui::Text("r0 %.1f R_E  alpha %.2f  tail x%.2f",
                impl->magnetosphere.subsolarR0(), impl->magnetosphere.alpha(),
                impl->magnetosphere.tailStretch());
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Subsolar standoff r0, flaring alpha and night-side stretch factor of the current Shue fit. r0 shrinks with dynamic pressure and with southward Bz.");
    ImGui::SameLine();
    if (ImGui::SmallButton("Fit##mag")) impl->camera.distance = 20.0f;
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip(impl->heliosphereView ? "Pull the camera back to 20 R_E. With the heliosphere view ON the zoom limit is 200 R_E (45 R_E when it is OFF)." : "Pull the camera back to 20 R_E. That fits the dayside cavity and the L <= 6 shells; the real tail is longer than 20 R_E, so its far end always runs off screen. The zoom limit is 45 R_E (see the solar wind river).");

    // Lote 5E: rio de viento solar (particulas). Vive entre 18 y 28 R_E del
    // centro, asi que el primer encendido aleja la camara a 38 R_E.
    bool showRiver = impl->swRiverVisible;
    if (ImGui::Checkbox("Solar wind river (particles)", &showRiver)) {
        impl->swRiverVisible = showRiver;
        impl->swRiver.setVisible(showRiver);
        if (showRiver && impl->camera.distance < 30.0f) impl->camera.distance = 38.0f;
    }
    bool instP = impl->instancedParticles;
    if (ImGui::Checkbox("Instanced particle quads", &instP)) {
        impl->instancedParticles = instP;
        impl->swRiver.setInstanced(instP);
    }
    if (ImGui::IsItemHovered())
        ImGui::SetItemTooltip("DW.23 V3a: off by default = original GL_POINTS. On = instanced camera-facing quads with the same 400 positions, colors, sizes (0.17/0.38 R_E) and alpha (0.90/0.16). The x60 speed exaggeration and the data-age badge are unchanged.");
    bool tfSim = impl->tfSimulation;
    if (ImGui::Checkbox("GPU river (transform feedback)", &tfSim)) {
        impl->tfSimulation = tfSim;
        impl->swRiver.setTransformFeedback(tfSim);
    }
    if (ImGui::IsItemHovered())
        ImGui::SetItemTooltip("DW.24 V3b: off by default = original CPU simulation. On = 400 particles integrated on the GPU with ping-pong transform feedback buffers; the x60 exaggeration, Shue obstacle (from ShueMath.h) and recycle range are unchanged. The GPU recycle uses a hash, not mulberry32: trajectories are NOT bit-identical to the CPU path.");
    bool windState = impl->windStateMode;
    if (ImGui::Checkbox("Fast/slow wind state", &windState)) {
        impl->windStateMode = windState;
        impl->swRiver.setWindStateMode(windState);
    }
    if (ImGui::IsItemHovered())
        ImGui::SetItemTooltip("DW.31 V12: off by default = original web colour ramp. On = cyan emphasis for FAST (v>=500 km/s), amber for SLOW (v<=400), unchanged for TRANSITIONAL. Visual thresholds only, not a physical classification. Wind source and age stay visible in the HUD; the declared x60 exaggeration is unchanged.");
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("400 particles streaming antisunward, exactly like the web demo (IonosphereScene, 400 points, core + glow). They are born on the dayside, travel at v*60 (declared x60 exaggeration so the flow is visible in real time), get pushed sideways out of the Shue-1998 magnetopause and recycle at x = -28 R_E. Colour is the same ramp as the arrows: speed + southward Bz + density from the live NOAA RTSW wind. TRUE scale (1 unit = 1 R_E), so it only fits with the camera pulled back; the first toggle does that automatically. Animation only - no synthetic wind sample.");
    ImGui::Text("river: %.0f km/s  n %.1f cm^-3  Bz %+.1f nT  (%d particles)",
                impl->swRiver.currentSpeed(), impl->swRiver.currentDensity(),
                impl->swRiver.currentBz(), impl->swRiver.particleCount());
    ImGui::TextDisabled("wind: %s (+%.0f min) [%s]",
                        wind::statusLabel(impl->windStateInfo.status),
                        impl->windStateInfo.ageSec / 60.0,
                        wind::sourceLabel(impl->windStateInfo.status));
    if (impl->windStateMode)
        ImGui::TextDisabled("wind state: %s",
                            SolarWindRiver::windRegime(impl->swRiver.currentSpeed()));
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Wind values currently driving the river. Until a valid sample arrives it keeps the declared module defaults (400 km/s, 5 cm^-3, Bz 0), the same as the magnetosphere.");
    ImGui::SameLine();
    if (ImGui::SmallButton("Fit##river")) impl->camera.distance = 38.0f;
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Pull the camera back to 38 R_E, where the whole 18-28 R_E river fits at 45 deg FOV.");

    bool showVa = impl->vanAllenVisible;
    if (ImGui::Checkbox("Van Allen belts", &showVa)) {
        impl->vanAllenVisible = showVa;
        impl->vanAllen.setVisible(showVa);
        // El cinturon externo llega a 4.2-4.9 R_E: con la camara pegada solo
        // se veria el interno. Se aleja sola al encender.
        if (showVa && impl->camera.distance < 6.0f) impl->camera.distance = 8.0f;
    }
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Two wireframe tori: inner protons at L = 1.5 (stable, silver) and outer electrons at L = 4.2 - 0.08*Kp (amber; v2 parametric: only the direction of the storm-time effect is corrected, not an empirical fit). Brightness knots drift WEST for protons and EAST for electrons (0.05 rad/s). Torus axis is the geographic equator (dipole tilt ignored). The outer belt reaches 3.48-4.2 R_E, so use Fit. No live RBE feed: the outer-belt glow term stays at 0.");
    ImGui::Text("Kp %.1f  outer L %.2f R_E", sw.valid ? sw.kp : 0.0f, impl->vanAllen.outerL());
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Kp from the NOAA index bundle and the resulting outer-belt L shell. Kp <= 3 quiet, >= 5 storm: the electron belt moves outward as Kp rises.");
    ImGui::SameLine();
    if (ImGui::SmallButton("Fit##va")) impl->camera.distance = 8.0f;
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Zoom the camera out to 8 R_E so both belts fit on screen.");

    bool showWf = impl->westFordVisible;
    if (ImGui::Checkbox("West Ford 1963 ring", &showWf)) {
        impl->westFordVisible = showWf;
        impl->westFord.setVisible(showWf);
    }
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Static reconstruction of the May 1963 West Ford copper-dipole belt: 4096 deterministic samples in a single orbital plane (87.4 deg inclination, 3600-3680 km altitude, declared +/-0.6 deg thickness). Illustrative only - the node is a fixed declared value, with no propagation, no simulated rotation and no live data.");
    ImGui::TextDisabled("%d samples - declared reconstruction", impl->westFord.particleCount());

    ImGui::Separator();
    ImGui::TextDisabled("Live data layers (own network fetches)");
    HelpMarker("These four download their own data while their layer is visible, the Geospace panel (Windows menu) is open, or the Provider status section is expanded: WSPRnet every 5 min, NWS alerts every 5 min, CCMC WSA-ENLIL every 30 min, CelesTrak TLE hourly (catalogue reused for 6 h). Offline or empty means the layer draws nothing - there is no synthetic fallback - and the status line below says why.");
    const double tNowUi = (double)std::time(nullptr);

    bool showWspr = impl->wsprVisible;
    if (ImGui::Checkbox("WSPR arcs", &showWspr)) {
        impl->wsprVisible = showWspr;
        impl->wsprArcs.setVisible(showWspr);
        if (showWspr) impl->wsprNextFetch = 0.0;   // primer fetch inmediato
    }
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("One great-circle arc per live WSPRnet spot, TX to RX, based at ~190 km with a display-only bulge. Colour is the band (160m violet ... 6m magenta) and arcs fade out over the declared 10-minute TTL, capped at 40 spots. Source: the wsprnet.org volunteer network - this is reported data, not ours. No spots, no arcs.");
    if (impl->wsprAdapter.isFetching()) {
        ImGui::TextDisabled("WSPR: fetching...");
    } else if (impl->wsprSnap.valid) {
        ImGui::TextDisabled("WSPR: %d arcs (newest %.0f min old)", impl->wsprArcs.arcCount(),
                            tNowUi > impl->wsprSnap.timeUtc ? (tNowUi - impl->wsprSnap.timeUtc) / 60.0 : 0.0);
    } else {
        ImGui::TextDisabled("WSPR: %s", impl->wsprSnap.note.empty() ? "waiting for first fetch"
                                                                   : impl->wsprSnap.note.c_str());
    }

    bool showSat = impl->satVisible;
    if (ImGui::Checkbox("Satellites (TLE)", &showSat)) {
        impl->satVisible = showSat;
        impl->satLayer.setVisible(showSat);
        if (showSat) impl->satNextFetch = 0.0;   // evalua la puerta ya (C2a: encender no implica pedir)
    }
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Live TLE catalogue from CelesTrak. Amateur + stations is the default small download; 'Active' fetches the full catalogue. Fallback SatNOGS, then the on-disk cache. Positions are visual-grade: TLE mean elements plus J2 secular drift, no SGP4/SDP4, so they are not for tracking. Colour by regime: LEO cyan, MEO yellow, GEO magenta, HEO orange. Orbit rings are an instantaneous snapshot for a deterministic subset (max 150). No catalogue, nothing drawn.");
    if (impl->satVisible) {
        // C2b: que grupos de CelesTrak se piden y se fusionan. Cambiar de
        // seleccion no borra el catalogo actual: el siguiente pase lo sustituye.
        int sel = -1;
        for (int i = 0; i < kSatGroupPresetCount; ++i) {
            if (impl->satGroups == kSatGroupPresets[i].keys) sel = i;
        }
        const char* label =
            sel >= 0 ? kSatGroupPresets[sel].label : impl->satGroups.c_str();
        ImGui::SetNextItemWidth(170.0f);
        if (ImGui::BeginCombo("##satGroups", label)) {
            for (int i = 0; i < kSatGroupPresetCount; ++i) {
                const bool cur = (i == sel);
                if (ImGui::Selectable(kSatGroupPresets[i].label, cur)) {
                    impl->satGroups = kSatGroupPresets[i].keys;
                    impl->satAdapter.setGroups(splitGroups(impl->satGroups));
                    impl->satNextFetch = 0.0;   // evalua la puerta con los nuevos grupos
                    impl->satSchedulePending = false;
                }
                if (cur) ImGui::SetItemDefaultFocus();
            }
            ImGui::EndCombo();
        }
        if (ImGui::IsItemHovered())
            ImGui::SetItemTooltip("CelesTrak groups fetched and merged by NORAD (duplicate keeps the newest EPOCH). Each group has its own rate-limit gate: a 403 in one does not silence the others.");
        // Panel por grupo: estado copiado del adaptador al final de cada pase,
        // bajo mutex, sin IO ni gateFor() en el hilo de UI.
        if (impl->satVisible) {
            auto _g = impl->satAdapter.groupStatuses();
            if (!_g.empty() && ImGui::TreeNode("Per-group TLE gates")) {
                for (const auto& st : _g) {
                    ImGui::BulletText("%s",
                                      tlegroupstatus::formatRow(st, tNowUi).c_str());
                }
                ImGui::TreePop();
            }
        }
    }
    if (impl->satAdapter.isFetching()) {
        ImGui::TextDisabled("Satellites: fetching...");
    } else if (impl->satSnap.valid) {
        // Una sola linea: procedencia Y edad. La etiqueta es del snapshot y no
        // se muta (no pasa a "cache" por envejecer); la edad se calcula aqui
        // desde el epoch, asi que dice la verdad aunque el origen siga siendo
        // la descarga original.
        const double snapEpoch = impl->satSnapTime > 0.0 ? impl->satSnapTime : impl->satSnap.timeUtc;
        const double ageH = snapEpoch > 0.0 ? ((double)std::time(nullptr) - snapEpoch) / 3600.0 : 0.0;
        const int nGroups = (int)impl->satAdapter.groups().size();
        if (nGroups > 1) {
            // C2b: con varios grupos se dice cuantos, o el recuento de filas
            // no explica por que el catalogo es mayor que `active`.
            ImGui::TextDisabled("Satellites: %d drawn / %d (%s \u00b7 %.1f h, %d groups, %d rings)",
                                impl->satLayer.satCount(), (int)impl->satSnap.sats.size(),
                                impl->satAdapter.getSourceLabel().c_str(), ageH < 0.0 ? 0.0 : ageH,
                                nGroups, impl->satLayer.ringCount());
        } else {
            ImGui::TextDisabled("Satellites: %d drawn / %d (%s \u00b7 %.1f h, %d rings)",
                                impl->satLayer.satCount(), (int)impl->satSnap.sats.size(),
                                impl->satAdapter.getSourceLabel().c_str(), ageH < 0.0 ? 0.0 : ageH,
                                impl->satLayer.ringCount());
        }
    } else {
        ImGui::TextDisabled("Satellites: %s", impl->satSnap.note.empty()
                                                    ? "waiting for first fetch"
                                                    : impl->satSnap.note.c_str());
    }
    // Motivo informativo de la puerta de red (cache viva, reintento
    // programado, bloqueo). No es un error: va en gris, no en rojo.
    const std::string satStatus = impl->satAdapter.getStatusNote();
    if (!satStatus.empty()) ImGui::TextDisabled("  %s", satStatus.c_str());

    bool showCme = impl->cmeVisible;
    if (ImGui::Checkbox("CME front (ENLIL)", &showCme)) {
        impl->cmeVisible = showCme;
        impl->cme.setVisible(showCme);
        if (showCme) impl->cmeNextFetch = 0.0;
    }
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Shock front of the newest WSA-ENLIL simulation that publishes an Earth arrival time, drawn as a spherical cap (ENLIL half-angle) around the Sun-Earth axis. The 1 AU transit is ~215 R_E and cannot fit the camera, so the radius is a DECLARED linear compression of the model progress (1.8 -> 19.5 R_E): position in that range is not physical, the ETA and speed are. ENLIL forecasts an arrival, not a Dp. No event, nothing drawn.");
    if (impl->cmeSnap.hasEvent) {
        const CmeEvent& ev = impl->cmeSnap.event;
        ImGui::TextDisabled("ENLIL %s: %s (%.0f km/s, +/-%.0f deg%s)",
                            ev.simId.c_str(),
                            CmeAdapter::cmeCountdown(ev.arrivalUtc, tNowUi).c_str(),
                            (double)ev.speedKms, (double)ev.halfAngleDeg,
                            ev.earthGB ? ", Earth-directed" : "");
    } else if (impl->cmeAdapter.isFetching()) {
        ImGui::TextDisabled("ENLIL: fetching...");
    } else {
        ImGui::TextDisabled("ENLIL: %s", impl->cmeSnap.note.empty()
                                             ? "waiting for first fetch"
                                             : impl->cmeSnap.note.c_str());
    }

    bool showWhistler = impl->whistlerVisible;
    if (ImGui::Checkbox("Storm sprites + whistlers", &showWhistler)) {
        impl->whistlerVisible = showWhistler;
        impl->whistlers.setVisible(showWhistler);
        if (showWhistler) impl->stormNextFetch = 0.0;
    }
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("A sprite marker on each active NWS Severe Thunderstorm Warning centroid (CONUS only), plus the whistler duct through that point: the REAL IGRF dipole field line of the cell (Helliwell 1965 ducting), not an animation. No flash counts are claimed - the GLM granules are NetCDF and out of scope here - so this shows warned storms, not measured lightning. No warnings, nothing drawn.");
    if (impl->stormAdapter.isFetching()) {
        ImGui::TextDisabled("NWS: fetching...");
    } else if (impl->stormSnap.valid) {
        ImGui::TextDisabled("NWS: %d cells (CONUS warnings)", impl->whistlers.cellCount());
    } else {
        ImGui::TextDisabled("NWS: %s", impl->stormSnap.note.empty() ? "waiting for first fetch"
                                                                    : impl->stormSnap.note.c_str());
    }
        ImGui::EndMenu();
        }
    auto radioB = impl->getRadio();
    static const RadioPropSample kNoRp{};
    static const std::vector<RadioPropHistoryPoint> kNoAe{}, kNoS4{};
    const RadioPropSample& rp = radioB ? radioB->latest : kNoRp;
    const bool rpSim = radioB ? radioB->simulated : true;
    const bool rpGiro = radioB ? radioB->usedGiro : false;
    static const std::string kNoErrRp{};
    const std::string& rpErr = radioB ? radioB->error : kNoErrRp;
    const auto& rpAeH = radioB ? radioB->aeHist : kNoAe;
    const auto& rpS4H = radioB ? radioB->s4Hist : kNoS4;
    const StationPoint* rpStation = nullptr;
    bool rpPinned = false;
    {
        int n = impl->ionosondeLayer.getStationCount();
        if (!impl->pinnedCode.empty()) {
            for (int i = 0; i < n; i++) {
                const StationPoint* c = impl->ionosondeLayer.getSample(i);
                if (c && c->code == impl->pinnedCode) { rpStation = c; rpPinned = true; break; }
            }
            if (!rpStation) impl->pinnedCode.clear();  // station gone after refresh
        }
        if (!rpStation && impl->hoveredStation >= 0 && impl->hoveredStation < n) {
            rpStation = impl->ionosondeLayer.getSample(impl->hoveredStation);
        }
    }
    // Per-station values (real epoch for the diurnal term).
    double rpEpoch = (double)std::time(nullptr);
    float rpKp = currentKp();
    // M7 (plan 10): flujo X-ray del circuito (guard del patron del flare
    // del volumen) para el termino SID del LUF y el aviso de fadeout.
    float rpFlux = (impl->lastXray && impl->lastXray->latest.valid)
        ? impl->lastXray->latest.flux : 0.0f;
    float stMuf = 0, stFot = 0, stLuf = 0, stS4 = 0, stFar = 0, stSpF = 0;
    bool stHasData = false;
    if (rpStation) {
        stHasData = rpStation->valid && rpStation->muf > 0.0f;
        if (stHasData) {
            stMuf = rpStation->muf;
            stFot = RadioPropagationAdapter::deriveFOT(stMuf);
            stLuf = RadioPropagationAdapter::deriveLUF(stMuf, rpStation->foF2, rpStation->latDeg, rpStation->lonDeg, rpEpoch, rpFlux, rpKp);
            stS4 = RadioPropagationAdapter::deriveS4(rpStation->latDeg, rpStation->lonDeg, rpEpoch);
            stSpF = RadioPropagationAdapter::deriveSpreadF(rpStation->latDeg, rpStation->lonDeg, rpEpoch, rpKp);
            // M'-1: cadena TEC unica (rung 0 = grid mostrado SOLO si es TEC;
            // si no, nmF2-slab; si no, mock 15) -> Omega REAL a su FOT.
            const GridData& cg = impl->tecLayer.getGrid();
            const bool gridIsTec = cg.valid && impl->mapVariable == 0;
            int tecRung = -1;
            const float tecSI = RadioPropagationAdapter::resolveTecSI(
                gridIsTec, gridIsTec ? FaradayLayer::sampleGridTec(
                                           cg, rpStation->latDeg, rpStation->lonDeg, 15.0f)
                                     : 0.0f,
                rpStation->nmF2 > 0.0f, rpStation->nmF2, tecRung);
            stFar = (float)RadioPropagationAdapter::stationOmegaRad(
                        rpStation->latDeg, rpStation->lonDeg, tecSI, stFot * 1e6) *
                    57.29577951308232f;
        }
    }
    float showMuf = rpStation && stHasData ? stMuf : rp.muf;
    float showFot = rpStation && stHasData ? stFot : rp.fot;
    float showLuf = rpStation && stHasData ? stLuf : rp.luf;
    float showS4  = rpStation && stHasData ? stS4  : rp.s4;
    float showFaraday = rpStation && stHasData ? stFar : rp.faradayDeg;
    float showSpF = rpStation && stHasData ? stSpF : rp.spreadF;
        if (ImGui::BeginMenu("Radio Propagation")) {
    ImGui::TextWrapped("MUF/LUF/FOT + S4/AE/TAI (GIRO+NOAA)");
    HelpMarker("HF guide: transmit between LUF and MUF, best at FOT. S4/AE/TAI/Faraday/Spread-F warn of degradation. Hover a GIRO station (or click to pin) for its values; otherwise the global median is shown.");
    if (rpStation) {
        ImGui::TextColored(rpPinned ? ImVec4(1.0f, 0.85f, 0.3f, 1.0f) : ImVec4(0.6f, 0.9f, 1.0f, 1.0f),
            "%s (%s) %s", rpStation->name.c_str(), rpStation->code.c_str(),
            rpPinned ? "[pinned]" : "[hover]");
        if (ImGui::IsItemHovered()) ImGui::SetItemTooltip(
            impl->ionSourceMode.load() == Impl::SRC_KC2G_FALLBACK
                ? "Station source: kc2g failover (foF2/MUF/hmF2 measured, redistributed by prop.kc2g.com; B0/B1 fall back to IRI defaults). Click the station again or empty space to unpin."
                : "Station source: GIRO getbest (foF2/MUF/hmF2/B0 measured, rest derived). Click the station again or empty space to unpin.");
        if (rpPinned && ImGui::SmallButton("Unpin")) impl->pinnedCode.clear();
        // M4R-A: fila del panel en banda stale (6-24 h) — marcada, honesta.
        if (rpStation->stale && rpStation->valid) {
            ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.3f, 1.0f), "stale (%.1f h old)",
                (rpEpoch - rpStation->timeUtc) / 3600.0);
            if (ImGui::IsItemHovered()) ImGui::SetItemTooltip(
                "kc2g failover time-filter: this row is older than 6 h, so it still feeds panels but stays out of the interpolated maps.");
        }
        if (!stHasData) ImGui::TextColored(ImVec4(1.0f, 0.5f, 0.4f, 1.0f), "No data yet for this station");
        // Perfil directo del Ebre (solo EB040): SAO crudo via FTP, sin GIRO.
        if (rpStation->code == "EB040") {
            const EbroSample eb = impl->ebro.getLatest();
            ImGui::Separator();
            ImGui::Text("Ebro direct (FTP SAO)");
            if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Raw SAO4 profile from Observatori de l'Ebre (5-min cadence), no GIRO intermediary. Same data as the fof2-monitor app.");
            if (eb.valid) {
                ImGui::Text("foF2 %s MHz  MUF %s  M(D) %s",
                    ebFmt(eb.foF2, 2).c_str(), ebFmt(eb.muf, 1).c_str(), ebFmt(eb.mD, 2).c_str());
                if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Direct scaled characteristics. M(D) = MUF/foF2.");
                ImGui::Text("foF1 %s  foE %s  foEs %s",
                    ebFmt(eb.foF1, 2).c_str(), ebFmt(eb.foE, 2).c_str(), ebFmt(eb.foEs, 2).c_str());
                if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Lower layers: F1/E critical frequencies and sporadic-E.");
                ImGui::Text("fmin %s  fxI %s",
                    ebFmt(eb.fmin, 2).c_str(), ebFmt(eb.fxI, 2).c_str());
                if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("fmin = lowest echo; fxI = extraordinary-wave critical frequency.");
                ImGui::Text("h'F %s  h'F2 %s  h'E %s  h'Es %s",
                    ebFmt(eb.hF, 0).c_str(), ebFmt(eb.hF2, 0).c_str(),
                    ebFmt(eb.hE, 0).c_str(), ebFmt(eb.hEs, 0).c_str());
                if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Virtual heights (km) from the ionogram trace.");
                ImGui::Text("hmF2 %s  B0 %s  B1 %s",
                    ebFmt(eb.hmF2, 0).c_str(), ebFmt(eb.B0, 0).c_str(), ebFmt(eb.B1, 1).c_str());
                if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("True-height profile: F2 peak height plus Chapman shape parameters B0 (thickness) and B1 (shape).");
                double ageMin = (rpEpoch - eb.timeUtc) / 60.0;
                ImGui::TextDisabled("%s (%.0f min ago)", eb.sourceFile.c_str(), ageMin);
                if (stHasData && !std::isnan(eb.muf)) {
                    ImGui::Text("GIRO MUF %s (d %+.1f)",
                        ebFmt(rpStation->muf, 1).c_str(), rpStation->muf - eb.muf);
                    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Cross-check: GIRO DIDBase MUF minus direct SAO MUF. Small delta = consistent autoscaling.");
                }
            } else if (impl->ebro.isFetching()) {
                ImGui::TextDisabled("Ebro FTP: fetching SAO...");
            } else if (impl->ebro.blockedUntilUtc() > (double)std::time(nullptr)) {
                const std::time_t tt = (std::time_t)impl->ebro.blockedUntilUtc();
                std::tm g;
                #ifdef _WIN32
                gmtime_s(&g, &tt);
                #else
                gmtime_r(&tt, &g);
                #endif
                ImGui::TextDisabled("Ebro FTP: blocked until %02d:%02d UTC (unreadable body)",
                                    g.tm_hour, g.tm_min);
                if (ImGui::IsItemHovered()) ImGui::SetItemTooltip(
                    "The server answered but the SAO body could not be parsed. Fetching is paused for 2 h, like the TLE unreadable-body guard.");
            } else {
                ImGui::TextDisabled("Ebro FTP: %s", impl->ebro.getErrorMessage().empty() ?
                    "waiting for data..." : impl->ebro.getErrorMessage().c_str());
            }
            ImGui::Separator();
        }
    } else {
        ImGui::TextDisabled("Global median - hover a station");
        if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("No station under the cursor. Hover a GIRO dot on the globe, or click it to pin, to see per-station values.");
    }
    // FASE B (P3): la mediana global rp.* sigue al pase de datos vivo
    // (worker, §5); en replay se etiqueta "live" — nunca ambigua. Los
    // valores por estacion (pinned/hover) si siguen al replay via gsAct.
    if (!rpStation && impl->replayMode)
        ImGui::Text("MUF: %.1f MHz (live)", showMuf);
    else
        ImGui::Text("MUF: %.1f MHz", showMuf);
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip(rpStation ? "MUF(D): highest usable frequency at 3000 km (MHz), measured at this station. Above it there is no F2 reflection." : "MUF(D): highest usable frequency at 3000 km (MHz). Global GIRO median. Above it there is no F2 reflection.");
    ImGui::Text("FOT (0.85*MUF): %.1f MHz", showFot);
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("FOT = 0.85*MUF (ITU). Optimum working frequency: reliable ~90% of the time. Transmit here.");
    ImGui::Text("LUF: %.1f MHz", showLuf);
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("LUF: lowest usable frequency (MHz, ITU-style with daytime D-layer absorption + flare SID term, M7). Rises by day; during X-ray flares the D layer absorbs more and the LUF jumps (see the amber fadeout notice below).");
    // M7 (plan 10, P5 sellado): aviso ambar de fadeout cuando el termino de
    // flare del circuito supera 1 MHz-equivalente (~M1+). cosChi via densityDir
    // (theta = pi - lon, marco del motor — patron sellado M5) con el sol del
    // HUD (replay-coherente, M2). Solo con estacion pinned/hovered: el plan
    // habla del circuito actual.
    if (rpStation) {
        const float kPi = 3.14159265f;
        float phi = (90.0f - rpStation->latDeg) * kPi / 180.0f;
        float theta = kPi - rpStation->lonDeg * kPi / 180.0f;   // convencion del motor
        glm::vec3 rd(sinf(phi) * cosf(theta), cosf(phi), sinf(phi) * sinf(theta));
        float cosChi = glm::dot(rd, glm::normalize(impl->sunDirection));
        // Trigger con la MISMA fuente de verdad del termino flare (P4):
        // flareAbsorption. dayFactor del panel = max(0, cosChi); deriveLUF usa
        // dayF lstH por dentro — caveat dayF-vs-cosChi del sello (ambos
        // monotonos en F, trigger advisory, sin falsa precision).
        if (RadioPropagationAdapter::flareAbsorption(rpFlux, fmaxf(0.0f, cosChi)) > 1.0f) {
            float dB = RadioPropagationAdapter::dRegionAbsorptionDb(cosChi, rpFlux, rpKp);
            ImGui::TextColored(ImVec4(1.0f, 0.78f, 0.25f, 1.0f),
                "D-region fadeout: +%.1f dB", dB);
            if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("SID (sudden ionospheric disturbance): the ongoing X-ray flare enhances D-layer absorption and closes the lower HF bands. Model total absorption in dB (Sauer-Wilkinson simplified: flare + auroral Kp terms at this point). Fades out as the flare decays.");
        }
    }
    // S-5: semaforo de alertas sobre bundles publicados (0 red nueva).
    // El aviso ambar M7 de arriba se MANTIENE como detalle de flare: la regla
    // X del motor lee la misma fuente (rpFlux/XraySample) y el panel lleva el
    // estado — conectado por fuente de verdad, sin duplicar logica.
    {
        const alerts::Engine& ae = impl->alerts_;
        auto lvlCol = [](int l) {
            if (l == alerts::RED) return ImVec4(0.9f, 0.2f, 0.2f, 1.0f);
            if (l == alerts::AMBER) return ImVec4(1.0f, 0.8f, 0.0f, 1.0f);
            if (l == alerts::OFF) return ImVec4(0.5f, 0.5f, 0.5f, 1.0f);
            return ImVec4(0.3f, 0.9f, 0.3f, 1.0f);
        };
        auto lvlTxt = [](int l) {
            return (l == alerts::RED) ? "RED" : (l == alerts::AMBER) ? "AMBER"
                                              : (l == alerts::OFF)   ? "OFF"
                                                                     : "GREEN";
        };
        ImGui::TextColored(lvlCol(ae.overall()), "Alerts: %s", lvlTxt(ae.overall()));
        if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Propagation alerts engine (S-5): rules over published bundles, no new fetches. Kp>=5, Bz<-10 nT, X-ray>=M, MUF drop>20% vs 24 h median. Red needs 2 consecutive samples. Gray OFF = missing data or short history (declared, never an alert).");
        const char* tn[4] = {"Kp", "Bz", "X-ray", "MUF drop"};
        for (int r = 0; r < 4; ++r) {
            ImGui::TextColored(lvlCol(ae.level(r)), "  %s: %s", tn[r], lvlTxt(ae.level(r)));
        }
        if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Per-rule state. Thresholds: Kp 4/5, Bz -5/-10 nT, X-ray C/M, MUF drop 10%/20% vs 24 h median (6+ samples over 3+ h or disabled).");
        int shown = 0;
        for (int i = (int)ae.events().size() - 1; i >= 0 && shown < 6; --i, ++shown) {
            const alerts::Event& ev = ae.events()[i];
            ImGui::TextDisabled("  %s %s -> %s", alerts::Engine::ruleName(ev.rule),
                                lvlTxt(ev.from), lvlTxt(ev.to));
        }
    }
    // S4 gauge 0..1
    ImVec4 s4Col(0.3f, 0.9f, 0.3f, 1.0f);
    if (showS4 > 0.3f) s4Col = ImVec4(1.0f, 0.8f, 0.0f, 1.0f);
    if (showS4 > 0.6f) s4Col = ImVec4(0.9f, 0.2f, 0.2f, 1.0f);
    ImGui::TextColored(s4Col, "S4: %.2f", showS4);
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("S4: ionospheric scintillation index 0-1 (fading). <0.2 slight, >0.3 moderate (GPS/HF suffer), >0.6 severe. Peaks at night near the equator.");
    ImGui::ProgressBar(glm::clamp(showS4, 0.0f, 1.0f), ImVec2(0, 0), "scintillation");
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("S4 normalized 0-1.");
    // AE gauge 0..1000 nT (global index). Lote 5A: Kyoto real si llego.
    const bool aeRealHud = impl->aeSnap.valid && !impl->aeSnap.samples.empty();
    const float aeShow = aeRealHud ? impl->aeSnap.samples.back().ae : rp.ae;
    ImVec4 aeCol(0.3f, 0.9f, 0.3f, 1.0f);
    if (aeShow > 300) aeCol = ImVec4(1.0f, 0.8f, 0.0f, 1.0f);
    if (aeShow > 700) aeCol = ImVec4(0.9f, 0.2f, 0.2f, 1.0f);
    ImGui::TextColored(aeCol, "AE: %.0f nT (global%s)", aeShow,
                       aeRealHud ? ", Kyoto" : ", Kp proxy");
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("AE: auroral electrojet (nT). Real Kyoto WDC quicklook when available; otherwise a Kp proxy (authoritative source: Kyoto WDC). Kyoto lags by days to ~3 weeks by design. <100 quiet, >300 substorm, >700 storm. Auroras and degraded polar HF. Global index, not per station.");
    ImGui::ProgressBar(glm::clamp(aeShow / 1000.0f, 0.0f, 1.0f), ImVec2(0, 0), "auroral");
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("AE normalized 0-1000 nT.");
    ImGui::Text("TAI: %.1f / 3 (global)", rp.tai);
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("TAI: TEC activity 0-3 (Kp proxy). 0 quiet, 3 heavily disturbed. Anticipates GPS errors. Global index, not per station.");
    ImGui::ProgressBar(glm::clamp(rp.tai / 3.0f, 0.0f, 1.0f), ImVec2(0, 0), "tec activity");
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("TAI normalized 0-3.");
    ImGui::Text("Faraday @FOT %.1f MHz: %.0f deg", showFot, showFaraday);
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip(rpStation ? "Faraday rotation at this station (deg, one hop) at its FOT: real IGRF-14 field (vertical path) times its TEC chain. Rotates polarization; fading on linear/satellite antennas. See 3D vectors in Ionosphere." : "Median Faraday rotation (deg, one hop) over valid stations, each at its own FOT. Real IGRF-14 field times station TEC. See 3D vectors in Ionosphere.");
    ImGui::Text("Spread-F: %.0f %%", showSpF);
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Spread-F: % occurrence of spread echoes in the ionogram. Nocturnal equatorial/auroral. Causes fading and unstable MUF. The map uses a diverging colormap.");
    ImGui::ProgressBar(glm::clamp(showSpF / 100.0f, 0.0f, 1.0f), ImVec2(0, 0), "spread-F");
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Spread-F 0-100%.");
    std::vector<float> aeVals; for (auto& p : rpAeH) aeVals.push_back(p.value);
    std::vector<float> s4Vals; for (auto& p : rpS4H) s4Vals.push_back(p.value);
    if (!aeVals.empty()) ImGui::PlotLines("AE", aeVals.data(), (int)aeVals.size(), 0, nullptr, 0.0f, 800.0f, ImVec2(190, 30));
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("AE 24h (nT). Peaks = auroral substorms.");
    if (!s4Vals.empty()) ImGui::PlotLines("S4", s4Vals.data(), (int)s4Vals.size(), 0, nullptr, 0.0f, 1.0f, ImVec2(190, 30));
    if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("S4 24h (0-1). Rises at night near the equator.");
    if (rp.valid && rpSim)
        ImGui::TextColored(ImVec4(1.0f, 0.7f, 0.2f, 1.0f), "(simulated: offline)");
    else if (rp.valid && rpGiro)   // M4R-A: la mediana puede venir del failover
        ImGui::TextColored(ImVec4(0.5f, 1.0f, 0.5f, 1.0f),
            impl->ionSourceMode.load() == Impl::SRC_KC2G_FALLBACK ? "(kc2g real)" : "(GIRO real)");
    if (!rpErr.empty())
        ImGui::TextColored(ImVec4(1.0f, 0.4f, 0.4f, 1.0f), "Error: %s", rpErr.c_str());
        ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Windows")) {
            ImGui::MenuItem("Circuit", nullptr, &impl->showWinCircuit);
            ImGui::MenuItem("Legend", nullptr, &impl->showWinLegend);
            ImGui::MenuItem("Altitude", nullptr, &impl->showWinAlt);
            ImGui::MenuItem("Limb x3", nullptr, &impl->showWinLimb);
            ImGui::MenuItem("Timeline", nullptr, &impl->showWinTime);
            {
                // M11 kick-on-open preservado al conmutar Sun desde el menu.
                bool sunWasM = impl->sunVisible;
                if (ImGui::MenuItem("Sun", nullptr, &impl->sunVisible))
                    if (impl->sunVisible && !sunWasM) impl->sdoKick.store(true);
            }
            // Lote 3: resumen de WSPR / ENLIL / NWS (no enciende las capas).
            ImGui::MenuItem("Geospace", nullptr, &impl->geoPanelOpen);
            // Lote 4B: imagenes solares (LASCO C2 + D-RAP).
            ImGui::MenuItem("Solar imagery", nullptr, &impl->solarPanelOpen);
            // Lote 5D: espiral de Parker (esquema 2D con el viento real).
            ImGui::MenuItem("Parker spiral", nullptr, &impl->parkerPanelOpen);
            // Lote 5B: Voyager 1/2 (distancia real de JPL Horizons).
            ImGui::MenuItem("Voyager", nullptr, &impl->voyagerPanelOpen);
            ImGui::EndMenu();
        }
        ImGui::EndMainMenuBar();
    }

    if ((float)glfwGetTime() < impl->cineHintUntil && impl->hintMsg[0] != '\0') {
        ImGui::SetNextWindowPos(ImVec2((float)winW * 0.5f - 110.0f, (float)winH - 40.0f), ImGuiCond_Always);
        ImGui::Begin("##cinehint", nullptr,
            ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoInputs |
            ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoFocusOnAppearing);
        ImGui::TextColored(ImVec4(1.0f, 1.0f, 1.0f, 0.85f), "%s", impl->hintMsg);
        ImGui::End();
    }

    // Loading overlay: live data arrives in the background, globe is immediate.
    if (!impl->initialLoadDone.load()) {
        int done = impl->loadDone.load(), total = impl->loadTotal.load();
        ImGui::SetNextWindowPos(ImVec2((float)winW * 0.5f - 160.0f, (float)winH * 0.5f - 50.0f), ImGuiCond_Always);
        ImGui::SetNextWindowSize(ImVec2(320, 90), ImGuiCond_Always);
        ImGui::Begin("##loading", nullptr,
            ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoFocusOnAppearing);
        ImGui::Text("Downloading live data... %d/%d", done, total > 0 ? total : 5);
        ImGui::ProgressBar(total > 0 ? (float)done / (float)total : 0.0f, ImVec2(-1, 0), "");
        ImGui::TextDisabled("Globe, clouds and UI stay interactive.");
        ImGui::End();
    }

    // UI-081: izca incondicional por frame (082 exigencia critica) — vivia
    // dentro de Layers; el flag del menu la mataria con la ventana.
    // Tooltip + hover/pin: nearest station under the cursor on the globe.
    // Click (no drag) on a station pins it; click on empty space unpins.
    // The Radio Propagation panel shows the pinned station, else the hovered one.
    ImGuiIO& io2 = ImGui::GetIO();
    int hitIdx = -1;
    double curMX = 0.0, curMY = 0.0;
    if (!io2.WantCaptureMouse && impl->ionosondeLayer.isVisible() && impl->ionosondeLayer.getStationCount() > 0) {
        double mx, my;
        glfwGetCursorPos(window, &mx, &my);
        curMX = mx; curMY = my;
        float ndcX = (float)(2.0 * mx / winW - 1.0);
        float ndcY = (float)(1.0 - 2.0 * my / winH);
        hitIdx = impl->ionosondeLayer.hitTest(ndcX, ndcY, view, proj, glm::radians(12.0f));
        if (hitIdx >= 0) {
            const StationPoint* sp = impl->ionosondeLayer.getSample(hitIdx);
            if (sp) {
                ImGui::BeginTooltip();
                ImGui::Text("%s (%s)", sp->name.c_str(), sp->code.c_str());
                ImGui::Text("lat %.2f  lon %.2f", sp->latDeg, sp->lonDeg);
                ImGui::Text("foF2 %.2f MHz  MUF %.1f MHz", sp->foF2, sp->muf);
                ImGui::Text("hmF2 %.0f km  NmF2 %.2e m^-3", sp->hmF2, sp->nmF2);
                ImGui::Text("foE %s  foEs %s  fmin %s",
                    giroFmt(sp->foE, 2).c_str(), giroFmt(sp->foEs, 2).c_str(), giroFmt(sp->fmin, 2).c_str());
                ImGui::Text("B0 %s km  B1 %s",
                    giroFmt(sp->B0, 0).c_str(), giroFmt(sp->B1, 1).c_str());
                // M4R-A: fila en banda stale (kc2g 6-24 h / EG931) — marca.
                if (sp->stale && sp->valid)
                    ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.3f, 1.0f),
                        "stale row (>6 h; maps exclude it)");
                // M4 (P4): fuera de la lista prioritaria -> catalogo visible
                // sin polling (dropdown): avisarlo en el tooltip (en modo
                // kc2g TODAS las filas mostradas traen dato del failover).
                if (!impl->giro.isPolled(sp->code) &&
                    impl->ionSourceMode.load() != Impl::SRC_KC2G_FALLBACK)
                    ImGui::TextDisabled("not polled (catalog only)");
                // Sparkline foF2 del historial real (paso 5 min; M4: hasta 6 h).
                // Busca en GIRO y DIAS.
                {
                    std::vector<float> fh;
                    for (const auto& s : impl->giro.copySamples()) {
                        if (s.code != sp->code) continue;
                        for (const auto& h : s.history) fh.push_back(h.foF2);
                        break;
                    }
                    if (fh.size() < 2) {
                        for (const auto& s : impl->dias.copySamples()) {
                            if (s.code != sp->code) continue;
                            for (const auto& h : s.history) fh.push_back(h.foF2);
                            break;
                        }
                    }
                    if (fh.size() >= 2) {
                        float mn = fh[0], mx = fh[0];
                        for (float v : fh) { mn = fminf(mn, v); mx = fmaxf(mx, v); }
                        if (mx - mn < 0.5f) { mx += 0.25f; mn -= 0.25f; }
                        ImGui::Text("foF2 %.1fh", (fh.size() - 1) * 5.0f / 60.0f);
                        ImGui::PlotLines("##fof2hist", fh.data(), (int)fh.size(), 0, nullptr, mn, mx, ImVec2(180, 36));
                    }
                }
                ImGui::TextDisabled("Click to pin this station");
                ImGui::EndTooltip();
            } else {
                hitIdx = -1;
            }
        }
    }
    impl->hoveredStation = hitIdx;
    {
        bool leftDown = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
        if (leftDown && !impl->mouseLeftPrev) {
            impl->mouseDownX = curMX; impl->mouseDownY = curMY;
        }
        if (!leftDown && impl->mouseLeftPrev && !io2.WantCaptureMouse) {
            double dx = curMX - impl->mouseDownX, dy = curMY - impl->mouseDownY;
            if (dx * dx + dy * dy < 36.0 && impl->ionosondeLayer.isVisible()) {
                if (hitIdx >= 0) {
                    const StationPoint* sp = impl->ionosondeLayer.getSample(hitIdx);
                    if (impl->hfPickRx) {
                        // M8 (plan 11.4): «Pick RX...» — el click fija el RX del
                        // circuito (consume el click, no toca el pin).
                        if (sp) {
                            impl->hfRxCode = sp->code;
                            impl->hfCircuitDirty = true;
                        }
                        impl->hfPickRx = false;
                    } else if (sp && sp->code == impl->pinnedCode) {
                        impl->pinnedCode.clear();  // toggle off
                    } else if (sp) {
                        impl->pinnedCode = sp->code;
                    }
                } else if (impl->hfPickRx) {
                    impl->hfPickRx = false;   // click al vacio: cancela el pick (pin intacto)
                } else {
                    impl->pinnedCode.clear();
                }
            }
        }
        impl->mouseLeftPrev = leftDown;
    }

    drawSunPanel();  // M11: ventana Sun (disco SDO + ARs)
    drawGeospacePanel();  // Lote 3: resumen WSPR / ENLIL / NWS
    drawSolarImagesPanel();  // Lote 4B: LASCO C2 + D-RAP
    drawParkerPanel();  // Lote 5D: espiral de Parker (2D)
    drawVoyagerPanel();  // Lote 5B: Voyager 1/2 (JPL Horizons)

    // ---- M8 (plan 11.4): panel «Circuit» (TX/RX + matriz de bandas) ----
    {
        ImGui::SetNextWindowPos(ImVec2(10, 650), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(260, 400), ImGuiCond_FirstUseEver);
        const bool hfOpen = impl->showWinCircuit ? ImGui::Begin("Circuit") : false;
        impl->hfPanelOpen = hfOpen;
        if (hfOpen) {
            ImGui::TextWrapped("HF multi-hop circuit (MUF/FOT/LUF + band matrix)");
            HelpMarker("Great-circle path with N hops at virtual height h'. Hop MUF = foF2 at the reflection point times M(D) (Dudeney/ITU-R P.1240). Circuit LUF comes from the M7 D-region absorption grid (max over hops). Bands: open between LUF and FOT, marginal up to MUF, closed beyond. Drag the frequency slider or replay the timeline and the circuit follows.");
            if (ImGui::Checkbox("HF trace layer", &impl->hfTraceVisible))
                impl->hfCircuitDirty = true;   // encender pide grids frescos
            if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Draw the ray path as a camera-facing ribbon: green = hop open at the panel frequency, amber = marginal, red = closed. A brightness pulse travels along the arc. Without fresh data the route is still drawn in neutral grey, without pulse; markers are grey too and the attributes are not computed.");

            // TX/RX: combos sobre las estaciones visibles (catalogo incluido).
            std::vector<const StationPoint*> hfSts;
            hfSts.reserve(impl->ionosondeLayer.samples_.size());
            for (const auto& hfs : impl->ionosondeLayer.samples_) hfSts.push_back(&hfs);
            std::sort(hfSts.begin(), hfSts.end(),
                      [](const StationPoint* a, const StationPoint* b) { return a->code < b->code; });
            std::vector<std::string> hfTxNames, hfRxNames;
            hfTxNames.push_back("(pinned / DB049)");
            hfRxNames.push_back("(default EG931)");
            int hfTxSel = 0, hfRxSel = 0;
            for (const StationPoint* hfs : hfSts) {
                hfTxNames.push_back(hfs->code + " " + hfs->name);
                hfRxNames.push_back(hfs->code + " " + hfs->name);
                if (hfs->code == impl->hfTxCode) hfTxSel = (int)hfTxNames.size() - 1;
                if (hfs->code == impl->hfRxCode) hfRxSel = (int)hfRxNames.size() - 1;
            }
            std::vector<const char*> hfTxItems, hfRxItems;
            for (const auto& hn : hfTxNames) hfTxItems.push_back(hn.c_str());
            for (const auto& hn : hfRxNames) hfRxItems.push_back(hn.c_str());
            if (ImGui::Combo("TX", &hfTxSel, hfTxItems.data(), (int)hfTxItems.size())) {
                impl->hfTxCode = (hfTxSel == 0) ? std::string() : hfSts[(size_t)(hfTxSel - 1)]->code;
                impl->hfCircuitDirty = true;
            }
            if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Transmit end. Default: the pinned station (click a station on the globe), else DB049 (Dourbes) as in the demo.");
            if (ImGui::Combo("RX", &hfRxSel, hfRxItems.data(), (int)hfRxItems.size())) {
                impl->hfRxCode = (hfRxSel == 0) ? std::string() : hfSts[(size_t)(hfRxSel - 1)]->code;
                impl->hfCircuitDirty = true;
            }
            if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Receive end. Default: EG931 (Fairford) as in the demo.");
            ImGui::SameLine();
            if (impl->hfPickRx) {
                ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.9f, 0.6f, 0.2f, 1.0f));
                if (ImGui::Button("Pick RX...")) impl->hfPickRx = false;
                ImGui::PopStyleColor();
            } else {
                if (ImGui::Button("Pick RX...")) impl->hfPickRx = true;
            }
            if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Next click on a station marker on the globe fixes RX (the pin is left untouched).");
            if (impl->hfPickRx)
                ImGui::TextColored(ImVec4(1.0f, 0.75f, 0.3f, 1.0f), "pick mode: click a station...");
            if (ImGui::SliderFloat("Freq (MHz)", &impl->hfFreqMHz, 1.0f, 30.0f, "%.1f"))
                impl->hfCircuitDirty = true;
            ImGui::TextDisabled("ray height: 'Explode' x%.1f + 'Altitude' %+g km over h'",
                                 (double)impl->explodeFactor,
                                 (double)(impl->altKm - 300.0f));

            const HFCircuitResult& hfR = impl->hfTrace.result();
            if (!impl->hfCircuitFresh) {
                char hfWhy[192];
                const char* src = impl->hfCircuitSource.c_str();
                if (impl->hfCircuitHistSpan <= 0.0) {
                    std::snprintf(hfWhy, sizeof(hfWhy),
                                  "HF circuit: sin datos %s (historial vacio)",
                                  src);
                } else if (impl->hfCircuitGapSec <= 0.0) {
                    std::snprintf(hfWhy, sizeof(hfWhy),
                                  "HF circuit: sin datos %s en este epoch "
                                  "(antes del historial; hist %.1f h)",
                                  src, impl->hfCircuitHistSpan);
                } else {
                    std::snprintf(hfWhy, sizeof(hfWhy),
                                  "HF circuit: sin datos %s en este epoch "
                                  "(hist %.1f h; %s)",
                                  src, impl->hfCircuitHistSpan,
                                  irtamstate::staleGapText(
                                      impl->hfCircuitGapSec).c_str());
                }
                ImGui::TextDisabled("%s", hfWhy);
                ImGui::TextDisabled("sin datos: MUF/FOT/LUF y matriz no disponibles");
            } else if (!hfR.valid) {
                ImGui::TextDisabled("Waiting for TX/RX coordinates + grids...");
            } else {
                ImGui::Text("D %.0f km   %d hop(s)", hfR.distKm, hfR.nHops);
                ImGui::Text("h' %.0f km   elev %.1f deg", hfR.hVirtualKm, hfR.elevDeg);
                ImGui::Text("MUF %.1f   FOT %.1f   LUF %.1f MHz", hfR.mufMHz, hfR.fotMHz, hfR.lufMHz);
                // Matriz de bandas (plan 11.4, literales: 160..10 m).
                static const char* hfBands[10] = { "160 m", "80 m", "60 m", "40 m", "30 m",
                                                   "20 m", "17 m", "15 m", "12 m", "10 m" };
                static const float hfFreqs[10] = { 1.8f, 3.5f, 5.3f, 7.0f, 10.1f,
                                                   14.0f, 18.1f, 21.0f, 24.9f, 28.0f };
                for (int i = 0; i < 10; i++) {
                    ImGui::Text("%-6s", hfBands[i]);
                    ImGui::SameLine();
                    ImGui::Text("%5.1f MHz", hfFreqs[i]);
                    ImGui::SameLine();
                    const double pathLimit = hfc::pathLimitWithEs(
                        hfR.hopMufMHz, hfR.hopEsLimitMHz);
                    const hfc::BandState hfb = hfc::bandStateWithEs(
                        (double)hfFreqs[i], hfR.lufMHz, hfR.fotMHz, hfR.mufMHz, pathLimit);
                    if (hfb == hfc::BAND_OPEN)
                        ImGui::TextColored(ImVec4(0.3f, 1.0f, 0.4f, 1.0f), "open");
                    else if (hfb == hfc::BAND_MARGINAL)
                        ImGui::TextColored(ImVec4(1.0f, 0.75f, 0.3f, 1.0f), "marginal");
                    else
                        ImGui::TextColored(ImVec4(1.0f, 0.35f, 0.35f, 1.0f), "closed");
                }
                if (impl->replayMode)
                    ImGui::TextDisabled("replay: circuit follows the epoch");
            }
        }
        if (impl->showWinCircuit) ImGui::End();
        // Marcadores + etiquetas proyectadas TX/RX (plan 11.3: discos en
        // espacio de pantalla — proyeccion mundo->NDC->pixel del frame).
        const HFCircuitResult& hfR2 = impl->hfTrace.result();
        if (impl->hfTraceVisible && hfR2.valid) {
            auto hfMarker = [&](const char* label, double lat, double lon, const ImVec4& col) {
                const glm::vec3 wp = densityDir((float)lat, (float)lon);
                const glm::vec4 cp = proj * view * glm::vec4(wp, 1.0f);
                if (cp.w <= 0.0f) return;   // detras de la camara
                const float sx = (float)winW * (0.5f + 0.5f * cp.x / cp.w);
                const float sy = (float)winH * (0.5f - 0.5f * cp.y / cp.w);
                ImDrawList* dl = ImGui::GetBackgroundDrawList();
                dl->AddCircleFilled(ImVec2(sx, sy), 5.0f, ImGui::GetColorU32(col));
                dl->AddText(ImVec2(sx + 8.0f, sy - 7.0f), ImGui::GetColorU32(col), label);
            };
            const glm::vec3 hfGrey = hfc::traceColorNoData();
            const ImVec4 hfMarkerCol(hfGrey.x, hfGrey.y, hfGrey.z, 1.0f);
            hfMarker("TX", hfR2.txLatDeg, hfR2.txLonDeg,
                     impl->hfCircuitFresh ? ImVec4(0.4f, 1.0f, 0.5f, 1.0f) : hfMarkerCol);
            hfMarker("RX", hfR2.rxLatDeg, hfR2.rxLonDeg,
                     impl->hfCircuitFresh ? ImVec4(0.5f, 0.8f, 1.0f, 1.0f) : hfMarkerCol);
        }
    }

    // ---- Legend: active color scale of the spherical layer (units + range) ----
    {
        static const char* LEG_NAMES[12] = { "TEC", "foF2", "MUF", "hmF2", "NmF2", "LUF", "FOT", "Spread-F", "IRTAM foF2", "IRTAM hmF2", "IRTAM B0", "IRTAM B1" };
        static const char* LEG_UNITS[12] = { "TECU", "MHz", "MHz", "km", "e/m3", "MHz", "MHz", "%", "MHz", "km", "km", "[]" };
        int li = glm::clamp(impl->mapVariable, 0, 11);
        if (impl->showWinLegend) {
        ImGui::SetNextWindowPos(ImVec2(10, (float)winH - 130), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(220, 110), ImGuiCond_FirstUseEver);
        ImGui::Begin("Legend");
        ImGui::Text("%s [%s] (%s)", LEG_NAMES[li], LEG_UNITS[li], impl->tecLayer.getColormapName().c_str());
        if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Active scale of the spherical color layer. It follows the Variable selector and the manual Colormap override.");
        // Hover-solo: aislar la entrada bajo el cursor (se aplica en el
        // render 3D del frame siguiente; None = todo normal).
        impl->legendSolo = App::Impl::SoloTarget::None;
        if (ImGui::IsItemHovered()) impl->legendSolo = App::Impl::SoloTarget::Main;
        if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Hover to isolate this layer (solo).");
        if (impl->peakShell.isVisible()) ImGui::TextDisabled("F2peak [logNe] (plasma)");
        if (ImGui::IsItemHovered() && impl->peakShell.isVisible()) impl->legendSolo = App::Impl::SoloTarget::Peak;
        if (impl->tecColShell.isVisible()) ImGui::TextDisabled("modelTEC [TECU] (viridis, <=20000 km)");
        if (ImGui::IsItemHovered() && impl->tecColShell.isVisible()) impl->legendSolo = App::Impl::SoloTarget::Model;
        if (impl->volumeLayer.isVisible()) {
            ImGui::Text("Volume [%s] (%s)", impl->volumeMode == 1 ? "chapman" : "logNe",
                        impl->volumeMode == 1 ? "fixed" : impl->volumeLayer.getColormapName().c_str());
            if (ImGui::IsItemHovered()) {
                impl->legendSolo = App::Impl::SoloTarget::Volume;
                ImGui::SetItemTooltip("Hover to isolate the volume. Mode Chapman shows fixed D/E/F1/F2 colors.");
            }
        }
        if (impl->tecLayer.getGrid().valid && impl->tecLayer.isVisible()) {
            float mn, mx;
            impl->tecLayer.getDisplayRange(mn, mx);
            const std::vector<float>& cm = impl->tecLayer.getColormap();
            ImVec2 p = ImGui::GetCursorScreenPos();
            const float bw = 190.0f, bh = 14.0f;
            const int NST = 64;
            for (int i = 0; i < NST; i++) {
                int ci = (i * 255) / (NST - 1);
                ImU32 c = IM_COL32((int)(cm[ci * 3 + 0] * 255), (int)(cm[ci * 3 + 1] * 255),
                                   (int)(cm[ci * 3 + 2] * 255), 255);
                ImGui::GetWindowDrawList()->AddRectFilled(
                    ImVec2(p.x + bw * i / NST, p.y), ImVec2(p.x + bw * (i + 1) / NST, p.y + bh), c);
            }
            ImGui::GetWindowDrawList()->AddRect(p, ImVec2(p.x + bw, p.y + bh), IM_COL32(255, 255, 255, 90));
            ImGui::Dummy(ImVec2(bw, bh + 2.0f));
            auto fmtR = [](float v, char* b, size_t n) {
                if (v != 0.0f && (fabsf(v) >= 10000.0f || fabsf(v) < 0.01f)) snprintf(b, n, "%.2e", v);
                else snprintf(b, n, "%.2f", v);
            };
            char bmn[32], bmx[32];
            fmtR(mn, bmn, sizeof(bmn)); fmtR(mx, bmx, sizeof(bmx));
            ImGui::TextUnformatted(bmn);
            float tw = ImGui::CalcTextSize(bmx).x;
            ImGui::SameLine();
            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x - tw);
            ImGui::TextUnformatted(bmx);
            // Timestamp del dato + modo (como las imagenes 1 y 4) + edad tickeando.
            double dts = (double)std::time(nullptr);
            bool isReplayTs = false;
            {
                std::lock_guard<std::mutex> tlk(impl->tecHistMutex);
                if (impl->replayMode && impl->tecHist.size() >= 2) {
                    size_t ri0 = (size_t)impl->replayPos;
                    if (ri0 >= impl->tecHist.size() - 1) ri0 = impl->tecHist.size() - 2;
                    double rf = impl->replayPos - (double)ri0;
                    dts = impl->tecHist[ri0].timestamp * (1.0 - rf) + impl->tecHist[ri0 + 1].timestamp * rf;
                    isReplayTs = true;
                } else if (!impl->tecHist.empty()) {
                    dts = impl->tecHist.back().timestamp;
                }
            }
            char dbuf[48] = "--:--:--";
            {
                std::time_t tt = (std::time_t)dts;
                std::tm g;
#ifdef _WIN32
                gmtime_s(&g, &tt);
#else
                gmtime_r(&tt, &g);
#endif
                strftime(dbuf, sizeof(dbuf), "%H:%M:%S", &g);
            }
            double ageSec = difftime(std::time(nullptr), (std::time_t)dts);
            if (isReplayTs) {
                ImGui::Text("FRAME %s REPLAY", dbuf);
                if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Frame time (UTC) of the displayed replay grid. Scrub or play to move it.");
            } else if (ageSec > 1800.0) {
                ImGui::TextColored(ImVec4(1.0f, 0.7f, 0.2f, 1.0f), "DATA %s LIVE (stale %.0fm)", dbuf, ageSec / 60.0);
                if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Data older than 30 min: source unreachable, showing the last valid grid.");
            } else {
                ImGui::Text("DATA %s LIVE (+%.0fs)", dbuf, ageSec < 0.0 ? 0.0 : ageSec);
                if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Data time (UTC) of the displayed TEC grid + its age ticking every second. New frame every ~5 min (or 10 min from preload).");
            }
        } else {
            ImGui::TextDisabled(impl->tecLayer.isVisible() ? "waiting for data..." : "color layer hidden");
        }
        ImGui::End();
        }
    }

    // S-4: overlay del tour didactico (solo mientras corre).
    if (impl->tourOn) {
        ImGui::Begin("Guided tour");
        const tour::State st = tour::eval(impl->tourT);
        const tour::Key& k = tour::key(st.index);
        ImGui::Text("Stop %d / 4", st.index + 1);
        ImGui::TextWrapped("%s", impl->tourSpanish ? k.es : k.en);
        ImGui::TextDisabled("T / click = exit - ES/EN in System menu");
        ImGui::End();
    }

    // ---- Altitude ruler (Fase 1): 60-700 km + pico bajo pin/hover ----
    {
        if (impl->showWinAlt) {
        ImGui::SetNextWindowPos(ImVec2((float)winW - 345.0f, 290.0f), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(112, 300), ImGuiCond_FirstUseEver);
        ImGui::Begin("Altitude");
        // Ancla: pineada, si no hover.
        const StationPoint* anchor = nullptr;
        {
            int n = impl->ionosondeLayer.getStationCount();
            if (!impl->pinnedCode.empty()) {
                for (int i = 0; i < n; i++) {
                    const StationPoint* c = impl->ionosondeLayer.getSample(i);
                    if (c && c->code == impl->pinnedCode) { anchor = c; break; }
                }
            }
            if (!anchor && impl->hoveredStation >= 0 && impl->hoveredStation < n)
                anchor = impl->ionosondeLayer.getSample(impl->hoveredStation);
        }
        float peakAlt = -1.0f, peakLog = 0.0f;
        if (anchor && anchor->valid && impl->lastVolume.valid) {
            for (int a = 0; a < impl->lastVolume.altRes; a++) {
                float h = volumeAltKm(a, impl->lastVolume.altRes,
                                      impl->lastVolume.altMinKm, impl->lastVolume.altMaxKm);
                float v = sampleVolume(impl->lastVolume, anchor->latDeg, anchor->lonDeg, h);
                float lg = 8.0f + 4.5f * v;
                if (lg > peakLog) { peakLog = lg; peakAlt = h; }
            }
        }
        ImVec2 p = ImGui::GetCursorScreenPos();
        const float trackH = 200.0f, trackX = p.x + 24.0f;
        const float A0 = 60.0f, A1 = 700.0f;
        auto yOf = [&](float alt) {
            return p.y + trackH * (1.0f - (alt - A0) / (A1 - A0));
        };
        ImDrawList* dl = ImGui::GetWindowDrawList();
        dl->AddLine(ImVec2(trackX, p.y), ImVec2(trackX, p.y + trackH), IM_COL32(140, 140, 140, 255), 2.0f);
        struct Mark { float alt; const char* label; };
        static const Mark marks[] = { {75.0f, "D"}, {110.0f, "E"}, {180.0f, "F1"}, {300.0f, "F2"} };
        for (const auto& m : marks) {
            float y = yOf(m.alt);
            dl->AddLine(ImVec2(trackX - 5.0f, y), ImVec2(trackX + 5.0f, y), IM_COL32(140, 140, 140, 255), 1.0f);
            dl->AddText(ImVec2(trackX + 8.0f, y - 7.0f), IM_COL32(170, 170, 170, 255), m.label);
        }
        if (peakAlt > 0.0f) {
            float y = yOf(peakAlt);
            dl->AddTriangleFilled(ImVec2(trackX - 9.0f, y - 5.0f), ImVec2(trackX - 9.0f, y + 5.0f),
                                  ImVec2(trackX - 2.0f, y), IM_COL32(255, 220, 80, 255));
            char pb[32];
            snprintf(pb, sizeof(pb), "%.0f km", peakAlt);
            dl->AddText(ImVec2(trackX + 8.0f, yOf(peakAlt) - 24.0f), IM_COL32(255, 220, 80, 255), pb);
        } else {
            dl->AddText(ImVec2(p.x, p.y + trackH + 4.0f), IM_COL32(120, 120, 120, 255), "hover a station");
        }
        ImGui::Dummy(ImVec2(100, trackH + 22.0f));
        ImGui::End();
        }
    }

    // ---- Limb zoom (Fase 2): lupa del limbo este con el propio framebuffer ----
    if (impl->pipVisible && impl->showWinLimb) {
        ImGui::SetNextWindowPos(ImVec2((float)winW - 440.0f, (float)winH - 270.0f), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(340, 230), ImGuiCond_FirstUseEver);
        ImGui::Begin("Limb x3");
        glm::vec3 vd = glm::normalize(-camPos);
        glm::vec3 rr = glm::cross(vd, glm::vec3(0.0f, 1.0f, 0.0f));
        glm::vec2 uvc(-1.0f, -1.0f);
        if (glm::length(rr) > 1e-4f) {
            glm::vec3 limb = glm::normalize(rr);   // punto del limbo este
            glm::vec4 c = proj * view * glm::vec4(limb, 1.0f);
            if (c.w > 0.0f) {
                glm::vec3 ndc = glm::vec3(c) / c.w;
                if (ndc.x > -1.0f && ndc.x < 1.0f && ndc.y > -1.0f && ndc.y < 1.0f)
                    uvc = glm::vec2(ndc.x * 0.5f + 0.5f, ndc.y * 0.5f + 0.5f);
            }
        }
        if (uvc.x >= 0.0f) {
            // Region ~x3 sin distorsion (mismo aspecto que el display).
            float hw = 0.055f;
            float hh = hw * (320.0f / 190.0f) / ((float)winW / (float)winH);
            float x0 = glm::clamp(uvc.x - hw, 0.0f, 1.0f);
            float x1 = glm::clamp(uvc.x + hw, 0.0f, 1.0f);
            float y0 = glm::clamp(uvc.y - hh, 0.0f, 1.0f);
            float y1 = glm::clamp(uvc.y + hh, 0.0f, 1.0f);
            if (impl->limbCatReady)
                ImGui::Image((ImTextureID)(intptr_t)impl->limbFBO.colorTexture,
                             ImVec2(320, 190), ImVec2(0.0f, 1.0f), ImVec2(1.0f, 0.0f));   // UI-117B: verdad post-3b en Chapman
            else
                ImGui::Image((ImTextureID)(intptr_t)impl->sceneFBO.colorTexture,
                             ImVec2(320, 190), ImVec2(x0, y1), ImVec2(x1, y0));   // limb fix: sin espejo V (uvc ya es bottom-up; FBO fila 0 = abajo)
            if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("East limb magnified from the live framebuffer (scene without bloom). Watch shells stack edge-on.");
        } else {
            ImGui::TextDisabled("limb behind camera");
        }
        ImGui::End();
    }
    {
        if (impl->showWinTime) {
        ImGui::SetNextWindowPos(ImVec2((float)winW * 0.5f - 190.0f, (float)winH - 96.0f), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(380, 104), ImGuiCond_FirstUseEver);   // M4/P5: +1 linea de estado GIRO
        ImGui::Begin("Timeline");
        int nfr = 0;
        { std::lock_guard<std::mutex> tlk(impl->tecHistMutex); nfr = (int)impl->tecHist.size(); }
        // M4 (P5a): estado GIRO real para la linea de estado y el rango.
        GiroAdapter::GiroNetStatus gs = impl->giro.getNetStatus();
        if (!impl->replayMode) {
            if (impl->histLoading.load()) {
                // C1b/medido: el MB del progreso son BYTES DE RED REALES
                // (sumidero del adaptador); antes era frames x 20 760 B, que
                // contaba igual un frame de cache que uno descargado.
                const double mb =
                    (double)impl->histNetBytes.load() / (1024.0 * 1024.0);
                ImGui::Text("LIVE  (loading history %d/%d, %.1f MB red)",
                    impl->histDone.load(), impl->histTotal.load(), mb);
                if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Downloading past GloTEC frames in the background for instant replay (about 1 frame/s).");
            } else {
                ImGui::Text("LIVE  (%d frames)", nfr);
            }
            if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Live mode shows the latest TEC grid. Frames (live + preloaded history, up to 432) feed the replay. GIRO station history: %.1f h.", gs.histHours);
            // Selector de profundidad SIEMPRE visible (antes solo durante la
            // carga del historico, que es justo cuando no lo buscas). Detras
            // DEL tooltip LIVE, no del HelpMarker (regresion a80ec06).
            ImGui::Separator();
            ImGui::TextDisabled("GloTEC history: max 72 h (432 frames), always");
            if (ImGui::IsItemHovered())
                ImGui::SetItemTooltip("The app always requests the maximum GloTEC history supported (72 h / 432 frames). Frames on disk are kept up to 72 h.");
            if (nfr >= 2) {
                if (ImGui::Button("Replay session")) {
                    impl->replayMode = true;
                    impl->replayPlaying = true;
                    // M-irtam-replay-A: el cursor nace en el frame TEC mas
                    // viejo (equivale al antiguo replayPos = 0).
                    const double nowUtc0 = (double)std::time(nullptr);
                    impl->replayEpoch = nowUtc0 - 604800.0;
                    {
                        std::lock_guard<std::mutex> tlk(impl->tecHistMutex);
                        if (!impl->tecHist.empty())
                            impl->replayEpoch =
                                impl->tecHist.front().timestamp;
                    }
                }
                if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Enter replay: animates the stored TEC frames and the GIRO station history at the same time. Works with any Variable.");
            } else {
                ImGui::TextDisabled("Collecting frames... open Replay after 2+ fetches");
            }
        } else {
            if (ImGui::Button("Back to Live")) {
                impl->replayMode = false;
                impl->replayPlaying = false;
                applyColorLayer();  // refresh the live grid of the current variable
            }
            if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Exit replay and return to the live layer and previous variable.");
            ImGui::SameLine();
            if (ImGui::Button(impl->replayPlaying ? "Pause" : "Play")) {
                impl->replayPlaying = !impl->replayPlaying;
            }
            if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Play/pause the animation (loops over stored frames).");
            ImGui::SameLine();
            ImGui::SetNextItemWidth(90.0f);
            ImGui::SliderFloat("speed", &impl->replaySpeed, 0.5f, 8.0f, "%.1f fps");
            if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Replay speed in frames per second.");
            // M-irtam-replay-031 (toggle) + Opcion B: checkbox de modo
            // (marcado = union 168 h, defecto R2) + recogida UNICA de rangos
            // que alimenta slider, etiqueta de modo y DATA (misma cuenta
            // de locks).
            bool fullWin = !impl->replayLayerLoop;
            if (ImGui::Checkbox("Full 168 h window", &fullWin)) {
                impl->replayLayerLoop = !fullWin;
            }
            if (ImGui::IsItemHovered())
                ImGui::SetItemTooltip("Union 168 h loop (comparative scrub across zones) or per-layer loop (dense replay of the active layer only). Without layer history, always union.");
            const double nowUtcR = (double)std::time(nullptr);
            irtamstate::LayerRanges lr;
            {
                std::lock_guard<std::mutex> tlk(impl->tecHistMutex);
                if (!impl->tecHist.empty()) {
                    lr.tecOldest = impl->tecHist.front().timestamp;
                    lr.tecNewest = impl->tecHist.back().timestamp;
                }
            }
            if (gs.histHours > 0.0) {
                lr.giroNewest = nowUtcR;
                lr.giroOldest = nowUtcR - gs.histHours * 3600.0;
            }
            // Bounds por modo (union por defecto; capa con fallback).
            double sloB = nowUtcR - irtamstate::kIrtamReplayWindowSec;
            double shiB = nowUtcR;
            std::string modeLabel("Window: union 168 h");
            if (impl->replayLayerLoop) {
                const irtamstate::LayerLoopRange llr =
                    irtamstate::layerLoopRange(impl->mapVariable, nowUtcR,
                                              lr);
                if (llr.valid) {
                    sloB = llr.oldest;
                    shiB = llr.newest;
                    const char* fam = (impl->mapVariable == 0)    ? "TEC"
                                      : (impl->mapVariable <= 7) ? "GIRO"
                                                                 : "IRTAM";
                    char mb[64];
                    std::snprintf(mb, sizeof(mb), "Loop: %s %.1f h", fam,
                                  (shiB - sloB) / 3600.0);
                    modeLabel = mb;
                } else {
                    modeLabel = "Loop: layer with no history (union)";
                }
            }
            ImGui::TextDisabled("%s", modeLabel.c_str());
            if (ImGui::IsItemHovered())
                ImGui::SetItemTooltip("Active loop mode and span (live family + hours).");
            // M-irtam-replay-A (ruling R1 Q6): slider de TIEMPO con bounds
            // dinamicos del modo (union [0,96]; capa [hMin,hMax] reales);
            // scrubbing-pauses y Play/speed se conservan.
            if (impl->replayEpoch <= 0.0) impl->replayEpoch = sloB;
            float hoursBack =
                (float)((nowUtcR - impl->replayEpoch) / 3600.0);
            const float hMin = (float)((nowUtcR - shiB) / 3600.0);
            const float hMax = (float)((nowUtcR - sloB) / 3600.0);
            if (ImGui::SliderFloat("hours back", &hoursBack, hMin, hMax,
                                   "%.1f h")) {
                impl->replayEpoch = nowUtcR - (double)hoursBack * 3600.0;
                impl->replayPlaying = false;  // scrubbing pauses
            }
            if (ImGui::IsItemHovered())
                ImGui::SetItemTooltip("Scrub time over the active loop range "
                                      "(pauses playback). TEC covers [T-72,T], "
                                      "IRTAM [T-96,T-72]; overlap at T-72. In "
                                      "per-layer mode bounds follow the layer "
                                      "real data (per-layer bounds may exceed "
                                      "72 h with inherited frames). Switching "
                                      "Variable re-clamps the cursor into the "
                                      "new bounds when needed (never jumps to live).");
            ImGui::SameLine();
            char tbuf[32] = "--:--";
            {
                std::time_t tt = (std::time_t)impl->replayEpoch;
                std::tm g;
#ifdef _WIN32
                gmtime_s(&g, &tt);
#else
                gmtime_r(&tt, &g);
#endif
                strftime(tbuf, sizeof(tbuf), "%H:%M UTC", &g);
            }
            ImGui::TextUnformatted(tbuf);
            if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Replay epoch (UTC).");
            // Zonas declaradas (ruling CORRECCION 2: el TimeBar lo declara).
            // M-irtam-replay-038 (familia 022): en modo por capa la etiqueta
            // Zone: deriva del mismo dato real (LayerRanges + banda IRTAM)
            // que Loop/DATA; en union la via union queda byte-identica.
            if (impl->replayLayerLoop) {
                ImGui::TextDisabled(
                    "Zone: %s",
                    irtamstate::perLayerZoneName(impl->replayEpoch, nowUtcR,
                                                lr));
                if (ImGui::IsItemHovered())
                    ImGui::SetItemTooltip("Zone per-layer: sources with real "
                                          "data at the cursor (TEC/GIRO real "
                                          "ranges; IRTAM structural band "
                                          "[T-96,T-72]). The real span floats "
                                          "with cadence — 72 h is the nominal "
                                          "download window; frames older "
                                          "than T-72 h are inherited from "
                                          "disk, not downloaded. Titles "
                                          "report data availability at the "
                                          "cursor; HF route numbers (MUF/FOT/"
                                          "LUF) are interpolated usability "
                                          "(IDW + median floor + edge clamp), "
                                          "so their edges may not match.");
            } else {
                const irtamstate::ReplayZone rz = irtamstate::zoneForAge(
                    nowUtcR - impl->replayEpoch);
                ImGui::TextDisabled("Zone: %s", irtamstate::zoneName(rz));
                if (ImGui::IsItemHovered())
                    ImGui::SetItemTooltip("Union window zones — [T-96,T-72] IRTAM-only (sampled lerp) · [T-72,T] TEC (+ GIRO 6 h).");
            }
            // M-irtam-replay-025 (ruling R2 RELOJ): hora-dato de la capa
            // ACTIVA con rangos reales (reutiliza la recogida de arriba).
            {
                const bool busy = impl->irtamSampleBusy.load();
                const irtamstate::LayerDataTime ldt =
                    irtamstate::layerDataTime(impl->mapVariable,
                                             impl->replayEpoch, nowUtcR, lr,
                                             busy);
                if (ldt.dataEpoch > 0.0) {
                    if (ldt.stale) {
                        ImGui::TextDisabled(
                            "DATA %s%s",
                            irtamstate::formatTovShort(ldt.dataEpoch).c_str(),
                            irtamstate::staleSuffix(ldt, busy && impl->mapVariable >= 8 && impl->mapVariable <= 11).c_str());
                    } else {
                        ImGui::Text(
                            "DATA %s",
                            irtamstate::formatTovShort(ldt.dataEpoch).c_str());
                    }
                    if (ImGui::IsItemHovered())
                        ImGui::SetItemTooltip("Real data-time of the active layer (stale = clamped to its history edge or worker in progress). Shows the cursor-to-data distance; the worker notice applies to IRTAM layers only.");
                } else {
                    ImGui::TextDisabled("DATA no data on layer");
                }
            }
        }
        // M4 (P5a): linea de estado GIRO en ambos modos — rango real de replay
        // de estaciones y aviso de cortesia (rate-limit con reintento).
        // M4R-A (FASE A): la linea ES el badge de fuente (GIRO-live /
        // kc2g-fallback / model); en fallback resume el estado kc2g.
        if (impl->ionSourceMode.load() == Impl::SRC_KC2G_FALLBACK) {
            Kc2gAdapter::Kc2gStatus ks = impl->kc2g.getStatus();
            ImGui::TextColored(ImVec4(0.9f, 0.75f, 0.3f, 1.0f),
                "kc2g-fallback: %d/%d st (retry GIRO in %.0f min)",
                ks.panelUsable, ks.rows, gs.retryInMin);
            if (ImGui::IsItemHovered()) ImGui::SetItemTooltip(
                "GIRO is rate-limited: station data comes from the prop.kc2g.com failover (GIRO/WWROF, 1 req/cycle). The staggered GIRO round keeps retrying in the background; when it answers again the source switches back to GIRO-live automatically.");
        } else if (impl->ionSourceMode.load() == Impl::SRC_MODEL) {
            ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f),
                "model: no live station data");
            if (ImGui::IsItemHovered()) ImGui::SetItemTooltip(
                "No fresh GIRO or kc2g station data: climatological model in charge (M5).");
        } else if (gs.degraded > 0) {
            ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.3f, 1.0f),
                "GIRO-live: degraded, retry %.0f min", gs.retryInMin);
        } else {
            ImGui::Text("GIRO-live: %d/%d st  hist %.1f h", gs.withData, gs.polled, gs.histHours);
        }
        if (ImGui::IsItemHovered()) ImGui::SetItemTooltip("Polled GIRO stations and their history depth (the worst station limits station replay). Backoff protects the GIRO service.");
        ImGui::End();
        }
    }

    // ---- Etiquetas 3D ancladas (Fase 1) ----
    if (impl->labelsVisible) {
        auto project = [&](const glm::vec3& w, ImVec2& out) -> bool {
            if (glm::dot(glm::normalize(w), glm::normalize(camPos)) < 0.15f) return false;  // cara oculta
            glm::vec4 c = proj * view * glm::vec4(w, 1.0f);
            if (c.w <= 0.0f) return false;
            glm::vec3 ndc = glm::vec3(c) / c.w;
            if (ndc.x < -1.1f || ndc.x > 1.1f || ndc.y < -1.1f || ndc.y > 1.1f || ndc.z > 1.0f) return false;
            out = ImVec2((ndc.x * 0.5f + 0.5f) * (float)winW, (1.0f - (ndc.y * 0.5f + 0.5f)) * (float)winH);
            return true;
        };
        ImDrawList* fg = ImGui::GetForegroundDrawList();
        auto label = [&](const glm::vec3& w, const char* text, ImU32 col) {
            ImVec2 s;
            if (!project(w, s)) return;
            ImVec2 t(s.x + 12.0f, s.y - 26.0f);
            fg->AddLine(s, t, col, 1.0f);
            fg->AddCircleFilled(s, 2.5f, col);
            fg->AddText(t, col, text);
        };
        // 1) Pico F2 sobre pineada (si no, hover).
        if (impl->ionosondeLayer.isVisible()) {
            const StationPoint* a = nullptr;
            int n = impl->ionosondeLayer.getStationCount();
            if (!impl->pinnedCode.empty()) {
                for (int i = 0; i < n; i++) {
                    const StationPoint* c = impl->ionosondeLayer.getSample(i);
                    if (c && c->code == impl->pinnedCode) { a = c; break; }
                }
            }
            if (!a && impl->hoveredStation >= 0 && impl->hoveredStation < n)
                a = impl->ionosondeLayer.getSample(impl->hoveredStation);
            if (a && a->valid) {
                float hm = a->hmF2 > 0.0f ? a->hmF2 : 300.0f;
                char tb[64];
                snprintf(tb, sizeof(tb), "%s F2 %.0fkm", a->code.c_str(), hm);
                label(densityDir(a->latDeg, a->lonDeg) * (1.0f + hm / 6371.0f),
                      tb, IM_COL32(255, 220, 80, 255));
            }
        }
        // 2) Ovalo auroral (67N, meridiano de medianoche aprox).
        if (impl->auroraLayer.isVisible()) {
            glm::vec3 sd = glm::normalize(impl->sunDirection);
            float slon = glm::degrees(atan2f(sd.z, -sd.x)) + 180.0f;
            if (slon > 180.0f) slon -= 360.0f;
            label(densityDir(67.0f, slon) * (1.0f + 110.0f / 6371.0f),
                  "Aurora oval", IM_COL32(120, 255, 140, 255));
        }
        // 3) Shell TEC bajo camara.
        if (impl->tecLayer.isVisible()) {
            glm::vec3 cd = glm::normalize(camPos);
            float clat = glm::degrees(asinf(glm::clamp(cd.y, -1.0f, 1.0f)));
            float clon = glm::degrees(atan2f(cd.z, -cd.x));
            label(densityDir(clat, clon) * (1.0f + 300.0f / 6371.0f),
                  "TEC shell", IM_COL32(140, 200, 255, 255));
        }
    }

    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    }   // !uiHidden

    // DW.45: captura en proceso bajo demanda (F9).
    if (impl->captureRequested) {
        impl->captureRequested = false;
        const int w = winW, h = winH;
        std::vector<unsigned char> px((size_t)w * h * 4), flip((size_t)w * h * 4);
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glReadBuffer(GL_BACK);
        glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
        for (int y = 0; y < h; ++y)
            memcpy(&flip[(size_t)(h - 1 - y) * w * 4], &px[(size_t)y * w * 4], (size_t)w * 4);
        std::filesystem::create_directories("captures");
        char name[256];
        const std::time_t tt = std::time(nullptr);
        std::tm tm{};
#if defined(_WIN32)
        gmtime_s(&tm, &tt);
#else
        gmtime_r(&tt, &tm);
#endif
        std::strftime(name, sizeof(name), "captures/app_%Y%m%d_%H%M%S.png", &tm);
        const int ok = stbi_write_png(name, w, h, 4, flip.data(), w * 4);
        std::fprintf(stderr, "[Capture] %s ok=%d %dx%d\n", name, ok, w, h);
    }
}

void App::shutdown() {
    if (!impl) return;
    saveSettings();
    impl->shutdownRequested.store(true);
    { std::lock_guard<std::mutex> lk(impl->volMutex);
      impl->volStop = true; }
    impl->volCv.notify_all();
    if (impl->volThread.joinable()) impl->volThread.join();
    if (impl->fetchThread.joinable()) impl->fetchThread.join();
    // M0.2: esperar las precargas ANTES de destruir impl (leen impl).
    if (impl->histPreloadThread.joinable()) impl->histPreloadThread.join();
    if (impl->catalogPreloadThread.joinable()) impl->catalogPreloadThread.join();
    if (impl->irtamBackfillThread.joinable()) impl->irtamBackfillThread.join();  // M-IRTAM-F2 (P4)
    if (impl->irtamSampleThread.joinable()) impl->irtamSampleThread.join();  // M-irtam-replay-024 (M0.2)
    // A1: destruir recursos GL con contexto vivo (antes de glfwTerminate).
    impl->tecLayer.destroy();
    impl->volumeLayer.destroy();
    impl->peakShell.destroy();
    impl->tecColShell.destroy();
    impl->sliceLayer.destroy();
    impl->shellLayer.destroy();
    impl->ionosondeLayer.destroy();
    impl->solarWindLayer.destroy();
    impl->faradayLayer.destroy();
    impl->refShells.destroy();
    impl->geospace.destroy();
    impl->magnetosphere.destroy();
    impl->vanAllen.destroy();
    impl->westFord.destroy();
    impl->wsprArcs.destroy();
    impl->cme.destroy();
    impl->whistlers.destroy();
    impl->satLayer.destroy();
    impl->auroraLayer.destroy();
    impl->auroraCurtains.destroy();
    impl->swRiver.destroy();
    impl->helio.destroy();
    impl->helioProbes.destroy();
    impl->hfTrace.destroy();
    impl->solarPanel.shutdown();   // Lote 4B: texturas propias, contexto vivo

    if (impl->quadVAO) { glDeleteVertexArrays(1, &impl->quadVAO); impl->quadVAO = 0; }
    if (impl->quadVBO) { glDeleteBuffers(1, &impl->quadVBO); impl->quadVBO = 0; }
    impl->sceneFBO.destroy();
    impl->limbFBO.destroy();
    for (auto& fb : impl->bloomFBO) fb.destroy();
    for (auto& fb : impl->bloomMipFBO) fb.destroy();
    impl->compFBO.destroy();
    for (auto& fb : impl->histFBO) fb.destroy();

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    if (window) { glfwDestroyWindow(window); window = nullptr; }
    glfwTerminate();

    delete impl;
    impl = nullptr;
}
