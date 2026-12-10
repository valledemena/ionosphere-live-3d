#pragma once
// TOUR v2 - recorrido guiado declarativo: descubre las capas una a una con su
// camara/modo de visualizacion. PURO (sin GL, sin red, sin estado global): el
// reloj y la aplicacion de efectos los lleva App.
//
// Cada parada declara:
// - camara objetivo {rx, ry, dist} (se interpola suave desde la anterior),
// - `apply`: lineas en SINTAXIS de settings.cfg (mismo vocabulario que el
//   fichero real, aplicadas en memoria por App::applySettingsLines: cero
//   mapeo duplicado),
// - `replay`: activa el modo replay temporal en esa parada,
// - `capture`: guarda un PNG de la parada (evidencia) al llegar a la pose.
//
// Orden por coste: primero lo barato (atmosfera, terminador, estrellas,
// auroras), despues ionosfera/magnetosfera con la camara alejada, y los
// satelites AL FINAL porque recargan todo. La primera parada apaga todo para
// partir de un estado limpio.
namespace tour {

struct Stop {
    const char* id;
    const char* titleEs;
    const char* titleEn;
    const char* textEs;
    const char* textEn;
    float dur;           // segundos
    float rx, ry, dist;  // pose objetivo de camara
    const char* apply;   // lineas settings.cfg separadas por '\n' ("" = nada)
    bool replay;         // activa replay temporal
    bool capture;        // captura PNG de evidencia
};

// Apagado de todas las capas del recorrido (inicio y cierre).
#define TOUR_ALL_OFF \
    "showTerminator 0\nshowAtmosphere 0\nshowStars 0\ngreylineVisible 0\n" \
    "tecVisible 0\ntecColVisible 0\nsliceOn 0\ngiroStationsVisible 0\n" \
    "auroraVisible 0\nauroraCurtainsEnabled 0\nswRiverVisible 0\n" \
    "magnetosphereVisible 0\nmagnetosphereMouthFunnel 0\n" \
    "magnetosphereFieldLineV2 0\nthickFieldLines 0\nvanAllenVisible 0\n" \
    "refShellsVisible 0\ndstRingVisible 0\nelectrojetVisible 0\n" \
    "satellitesVisible 0\ncmeLayerVisible 0\nhfTraceVisible 0\n" \
    "dLayerEnabled 0\nwhistlerVisible 0\nwestFordVisible 0\n" \
    "sunVisible 0\nmoonCrossingEnabled 0\nplasmaEnabled 0\n" \
    "probeMarkersEnabled 0\nheliosphereView 0\n"

inline int count() { return 25; }

inline const Stop& stop(int i) {
    static const Stop k[25] = {
        // 0. Punto de partida limpio (apaga todo).
        {"start", "Inicio: todo apagado",
         "Start: everything off",
         "El recorrido parte de cero y va encendiendo una cosa cada vez.",
         "The tour starts from zero and switches on one thing at a time.",
         3.0f, 0.10f, 0.0f, 3.2f, TOUR_ALL_OFF, false, false},
        // 1. Atmosfera (lo mas barato).
        {"atmosphere", "Atmosfera",
         "Atmosphere",
         "Atmosfera aproximada (declarada): dispersion simple, no fisica de clima.",
         "Approximate atmosphere (declared): simple scattering, not weather physics.",
         5.0f, 0.15f, 0.5f, 2.2f, "showAtmosphere 1", false, true},
        // 2. Terminador.
        {"terminator", "Terminador",
         "Terminator",
         "Linea dia-noche: la ionosfera despierta con el Sol y decae de noche.",
         "Day-night line: the ionosphere wakes with the Sun and decays at night.",
         5.0f, 0.25f, 0.9f, 3.0f, "showTerminator 1", false, true},
        // 3. Estrellas.
        {"stars", "Estrellas",
         "Stars",
         "Fondo estelar: referencia de orientacion.",
         "Star background: orientation reference.",
         5.0f, 0.30f, 1.2f, 6.0f, "showStars 1", false, true},
        // 4. Greyline.
        {"greyline", "Greyline",
         "Greyline",
         "Frontera crepuscular: donde la ionosfera cambia de regimen.",
         "Twilight boundary: where the ionosphere changes regime.",
         5.0f, 0.10f, 1.5f, 1.8f, "greylineVisible 1", false, true},
        // 5. Ovalo auroral.
        {"aurora", "Ovalo auroral",
         "Auroral oval",
         "El ovalo se aviva con Kp alto y Bz sur (Ovation real).",
         "The oval brightens with high Kp and southward Bz (real Ovation).",
         5.0f, 1.20f, 1.8f, 3.0f, "auroraVisible 1", false, true},
        // 6. Cortinas.
        {"curtains", "Cortinas de aurora",
         "Aurora curtains",
         "Geometria 3D del ovalo; se limpia si el dato es invalido.",
         "3D geometry of the oval; cleared when the data is invalid.",
         5.0f, 1.20f, 2.2f, 3.5f, "auroraCurtainsEnabled 1", false, true},
        // 7. Concha TEC.
        {"tec", "Concha TEC",
         "TEC shell",
         "Contenido total de electrones (GloTEC real) sobre el globo.",
         "Total electron content (real GloTEC) over the globe.",
         5.0f, 0.30f, 2.6f, 4.5f, "tecVisible 1", false, true},
        // 8. Columna y corte.
        {"tecslice", "Columna TEC y corte",
         "TEC column and slice",
         "Columna y corte vertical del mismo dato, para leer alturas.",
         "Column and vertical slice of the same data, to read altitudes.",
         5.0f, 0.20f, 3.0f, 3.0f, "tecColVisible 1\nsliceOn 1", false, true},
        // 9. GIRO.
        {"giro", "Ionosondas GIRO",
         "GIRO ionosondes",
         "Estaciones reales que alimentan los modelos foF2/hmF2.",
         "Real stations feeding the foF2/hmF2 models.",
         5.0f, 0.20f, 3.3f, 3.5f, "giroStationsVisible 1", false, true},
        // 10. Anomalia ecuatorial.
        {"equatorial", "Anomalia ecuatorial",
         "Equatorial anomaly",
         "Dos crestas de densidad a +-15 grados del ecuador magnetico.",
         "Two density crests at +-15 degrees of the magnetic equator.",
         5.0f, 0.00f, 3.6f, 2.4f, "tecVisible 1", false, true},
        // 11. Rio de viento solar.
        {"river", "Rio de viento solar",
         "Solar wind river",
         "Particulas desviadas por la magnetopausa Shue (modelo declarado).",
         "Particles deflected by the Shue magnetopause (declared model).",
         5.0f, 0.20f, 0.0f, 8.0f, "swRiverVisible 1", false, true},
        // 12. Magnetopausa (camara alejada para ver la cavidad entera).
        {"magnetopause", "Magnetopausa Shue",
         "Shue magnetopause",
         "Cavidad diurna Shue-1998; sin cola real (fuera de alcance).",
         "Shue-1998 dayside cavity; no real tail (out of scope).",
         5.0f, 0.30f, 0.4f, 16.0f, "magnetosphereVisible 1", false, true},
        // 13. Lineas de campo v2 (vista amplia).
        {"fieldlinev2", "Lineas de campo v2 (modelo)",
         "Field lines v2 (model)",
         "Modelo dipolar + B_eff; cerradas naranja, separatriz cian.",
         "Dipole + B_eff model; closed orange, separatrix cyan.",
         5.0f, 0.30f, 0.8f, 16.0f,
         "magnetosphereFieldLineV2 1\nthickFieldLines 1", false, true},
        // 14. Cuspide/funnel (experimental).
        {"funnel", "Cuspide y funnel (experimental)",
         "Cusp and funnel (experimental)",
         "Overlay declarado hacia la boca de la cuspide: geometria, no MHD.",
         "Declared overlay towards the cusp mouth: geometry, not MHD.",
         5.0f, 0.50f, 1.2f, 10.0f, "magnetosphereMouthFunnel 1", false, true},
        // 15. Van Allen.
        {"vanallen", "Cinturones de Van Allen",
         "Van Allen belts",
         "Estructura dipolar ilustrativa de los cinturones.",
         "Illustrative dipolar structure of the belts.",
         5.0f, 0.40f, 1.6f, 8.0f, "vanAllenVisible 1", false, true},
        // 16. Rejillas de referencia.
        {"refshells", "Rejillas de referencia",
         "Reference shells",
         "Cascaras de referencia para situar alturas.",
         "Reference shells to place altitudes.",
         5.0f, 0.30f, 2.0f, 8.0f, "refShellsVisible 1", false, true},
        // 17. Anillo Dst y electrojet.
        {"stormring", "Anillo Dst y electrojet",
         "Dst ring and electrojet",
         "Corriente de anillo y electrojet equatorial (indices reales).",
         "Ring current and equatorial electrojet (real indices).",
         5.0f, 0.30f, 2.4f, 6.0f, "dstRingVisible 1\nelectrojetVisible 1", false, true},
        // 18. Ruta HF.
        {"hf", "Ruta HF",
         "HF path",
         "Ruta de propagacion HF multi-salto (MUF/LUF reales).",
         "Multi-hop HF propagation path (real MUF/LUF).",
         5.0f, 0.20f, 2.8f, 5.0f, "hfTraceVisible 1\ndLayerEnabled 1", false, true},
        // 19. Whistlers y West Ford.
        {"whistlers", "Whistlers y anillo West Ford",
         "Whistlers and West Ford ring",
         "Sprites/whistlers y el anillo de dipolos de 1963.",
         "Sprites/whistlers and the 1963 dipole ring.",
         5.0f, 0.30f, 3.2f, 4.0f, "whistlerVisible 1\nwestFordVisible 1", false, true},
        // 20. Sol y Luna.
        {"sunmoon", "Sol y Luna",
         "Sun and Moon",
         "Textura solar real y cruce de la Luna sobre el disco.",
         "Real solar texture and Moon crossing the disc.",
         5.0f, 0.10f, 3.5f, 3.5f, "sunVisible 1\nmoonCrossingEnabled 1", false, true},
        // 21. Plasma y sondas (heliosfera, camara muy alejada).
        {"heliosphere", "Plasma y sondas",
         "Plasma and probes",
         "Vista heliosferica con plasma y marcadores de sondas.",
         "Heliospheric view with plasma and probe markers.",
         5.0f, 0.30f, 3.8f, 25.0f,
         "plasmaEnabled 1\nprobeMarkersEnabled 1\nheliosphereView 1", false, true},
        // 22. Replay temporal.
        {"replay", "Replay temporal",
         "Time replay",
         "Reproductor del historico: el mismo dato en otro instante.",
         "History player: the same data at another instant.",
         5.0f, 0.10f, 4.2f, 4.0f, "heliosphereView 0", true, true},
        // 23. Satelites AL FINAL: es la capa que mas recarga.
        {"satellites", "Catalogo de satelites (ultimo: recarga)",
         "Satellite catalogue (last: heaviest)",
         "TLE reales de CelesTrak orbitando el globo. Por coste, va al final.",
         "Real CelesTrak TLEs orbiting the globe. Heaviest, so it goes last.",
         8.0f, 0.20f, 4.6f, 3.0f, "satellitesVisible 1", false, true},
        // 24. Cierre.
        {"close", "Fin del recorrido",
         "End of the tour",
         "Se apagan las capas del tour. La camara queda a tu disposicion.",
         "Tour layers are switched off. The camera is yours.",
         3.0f, 0.25f, 5.0f, 3.2f, TOUR_ALL_OFF, false, true},
    };
    return k[i < 0 ? 0 : (i >= 25 ? 24 : i)];
}

inline float total() {
    float t = 0.0f;
    for (int i = 0; i < count(); ++i) t += stop(i).dur;
    return t;
}

struct State {
    int index;       // parada activa 0..count-1
    float localT;    // tiempo dentro de la parada
    float rx, ry, dist;  // pose interpolada (suave desde la parada anterior)
    bool done;
};

// Pose inicial (parada -1 implicita: la de arranque de la app).
inline void startPose(float& rx, float& ry, float& dist) {
    rx = 0.0f;
    ry = 0.0f;
    dist = 3.2f;
}

inline float smooth(float u) {
    if (u <= 0.0f) return 0.0f;
    if (u >= 1.0f) return 1.0f;
    return u * u * (3.0f - 2.0f * u);
}

// t -> estado. Interpolacion suave entre la pose de la parada anterior y la
// actual dentro de cada tramo (sin saltos).
inline State eval(float t) {
    float acc = 0.0f;
    float pRx, pRy, pDist;
    startPose(pRx, pRy, pDist);
    if (t <= 0.0f) return {0, 0.0f, pRx, pRy, pDist, false};
    for (int i = 0; i < count(); ++i) {
        const Stop& s = stop(i);
        if (t < acc + s.dur) {
            const float u = smooth((t - acc) / s.dur);
            return {i, t - acc,
                    pRx + (s.rx - pRx) * u,
                    pRy + (s.ry - pRy) * u,
                    pDist + (s.dist - pDist) * u,
                    false};
        }
        acc += s.dur;
        pRx = s.rx;
        pRy = s.ry;
        pDist = s.dist;
    }
    const Stop& last = stop(count() - 1);
    return {count() - 1, last.dur, last.rx, last.ry, last.dist, true};
}

}  // namespace tour
